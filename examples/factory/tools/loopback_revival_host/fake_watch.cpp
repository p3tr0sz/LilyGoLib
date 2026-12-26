#if defined(LOOPBACK_REVIVAL_HOST_TEST)
/**
 * @file  fake_watch.cpp
 * @brief lwIP's loopback, the box of its task, and esp_timer (fake_watch.h).
 *
 * Modelled after the sources that belong to Arduino 2.0.17: IDF 4.4.7 and its esp-lwip a45be9e4. Look them up again when
 * the core is updated:
 *   - netif_loop_output(), src/core/netif.c: refuses a message that gets no memory or no place; asks lwIP's task only when
 *     its queue was empty, and ignores a refusal of that question
 *   - tcpip_try_callback(), src/api/tcpip.c: refuses when the box is full or there is no memory
 *   - timer_process_alarm(), esp_timer/src/esp_timer.c: what was missed is made up for, unless it may be skipped
 */
#include "fake_watch.h"

#include "esp_timer.h"
#include "lwip/netif.h"
#include "lwip/tcpip.h"

#include <list>
#include <string.h>

struct pbuf {
    pbuf *next;
    int message;
};

struct esp_timer {
    esp_timer_create_args_t args;
    int64_t alarm, period;                  /* 0: does not run */
};

static std::list<pbuf> s_messages;          /* also those that arrived: here no address comes twice */
static netif s_loopback;
static int s_loopback_places_taken;
static std::list<esp_timer *> s_timers;
static int64_t s_now_us;

FakeWatch watch;                            /* after what its constructor uses */

FakeWatch::FakeWatch()
{
    s_messages.clear();
    s_loopback = {};
    s_loopback_places_taken = 0;
}

/* ---------------------------------------------------------------- lwIP */

err_t tcpip_try_callback(void (*function)(void *arg), void *arg)
{
    if (!watch.has_memory || !watch.has_memory_for_questions || watch.box.size() >= BOX_PLACES) return ERR_MEM;
    watch.box.push_back({ function, arg });
    return ERR_OK;
}

netif *netif_find(const char *name)
{
    return watch.has_loopback && !strcmp(name, "lo0") ? &s_loopback : nullptr;
}

void netif_poll(netif *netif)
{
    watch.polls++;
    while (netif->loop_first) {
        pbuf *const first = netif->loop_first;
        netif->loop_first = first->next;
        if (!netif->loop_first) netif->loop_last = nullptr;
        s_loopback_places_taken--;
        watch.arrived.push_back(first->message);
    }
}

bool FakeWatch::send(int message)
{
    if (!has_memory || s_loopback_places_taken >= LOOPBACK_PLACES) return false;
    s_loopback_places_taken++;
    s_messages.push_back({ nullptr, message });
    pbuf *const last = &s_messages.back();
    const bool was_empty = !s_loopback.loop_first;
    if (was_empty) s_loopback.loop_first = last;
    else s_loopback.loop_last->next = last;
    s_loopback.loop_last = last;
    if (was_empty) tcpip_try_callback([](void *loopback) { netif_poll(static_cast<netif *>(loopback)); }, &s_loopback);
    return true;
}

void FakeWatch::fill_box()
{
    while (tcpip_try_callback([](void *) {}, nullptr) == ERR_OK) {}
}

void FakeWatch::lwip_answers_one()
{
    const Question question = box.front();
    box.pop_front();
    question.function(question.arg);
}

void FakeWatch::lwip_works()
{
    while (!box.empty()) lwip_answers_one();
}

/* ---------------------------------------------------------------- esp_timer */

esp_err_t esp_timer_create(const esp_timer_create_args_t *args, esp_timer_handle_t *timer)
{
    if (!watch.has_memory) return ESP_ERR_NO_MEM;
    *timer = new esp_timer{ *args, 0, 0 };
    watch.timers++;
    return ESP_OK;
}

esp_err_t esp_timer_start_periodic(esp_timer_handle_t timer, uint64_t period_us)
{
    if (timer->alarm || !watch.timers_start) return ESP_ERR_INVALID_STATE;
    timer->period = (int64_t)period_us;
    timer->alarm = s_now_us + timer->period;
    s_timers.push_back(timer);
    return ESP_OK;
}

esp_err_t esp_timer_stop(esp_timer_handle_t timer)
{
    if (!timer->alarm) return ESP_ERR_INVALID_STATE;
    timer->alarm = 0;
    s_timers.remove(timer);
    return ESP_OK;
}

esp_err_t esp_timer_delete(esp_timer_handle_t timer)
{
    if (timer->alarm) return ESP_ERR_INVALID_STATE;
    delete timer;
    watch.timers--;
    return ESP_OK;
}

static void run_timers_that_are_due()
{
    for (esp_timer *timer : std::list<esp_timer *>(s_timers)) {
        while (timer->alarm <= s_now_us) {
            const int64_t missed = (s_now_us - timer->alarm) / timer->period;
            timer->alarm = timer->args.skip_unhandled_events && missed > 1 ? s_now_us + timer->period : timer->alarm + timer->period;
            watch.timer_calls++;
            timer->args.callback(timer->args.arg);
        }
    }
}

void FakeWatch::time_passes(int ms)
{
    for (int i = 0; i < ms; i++) {
        s_now_us += 1000;
        run_timers_that_are_due();
    }
}

void FakeWatch::time_passes_while_lwip_works(int ms)
{
    for (int i = 0; i < ms; i++) {
        time_passes(1);
        lwip_works();
    }
}

void FakeWatch::sleeps(int ms)
{
    s_now_us += (int64_t)ms * 1000;
    run_timers_that_are_due();
}
#endif /* LOOPBACK_REVIVAL_HOST_TEST */
