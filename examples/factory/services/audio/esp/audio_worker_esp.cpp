/**
 * @file  audio_worker_esp.cpp
 * @brief The audio player's task on demand (audio_worker.h): the FreeRTOS calls worker_state needs,
 *        and a lifecycle log line with internal RAM when the task starts, can't start, exits or is
 *        stopped, so a device run shows the 16 KB going and coming back:
 *
 *   audio worker started (-16740): free_internal=35912 largest_internal=21504
 *   audio worker exits after 10 s idle (its 16 KB stack is freed next): free_internal=35940 ...
 *   audio worker exits for a pause (its 16 KB stack is freed next): free_internal=35940 ...
 *   audio worker can't start (no room for its 16 KB stack, request dropped): free_internal=...
 */
#ifdef ARDUINO

#include "audio_worker.h"

#include "core/lifecycle/lifecycle_log.h"
#include "core/memory/memory_probe.h"
#include "core/lifecycle/worker_state.h"
#include "services/board/board_lock.h"

#include <freertos/semphr.h>
#include <stdarg.h>
#include <stdio.h>

#define AUDIO_WORKER_STACK_KB  16   /* a beep's 4 KB AudioOutputLilyGo lives on it */
#define AUDIO_WORKER_PRIORITY  12
#define AUDIO_WORKER_IDLE_S    10   /* nothing to play for this long: the task exits (the log says so in words) */

static QueueHandle_t s_requests = NULL;
static TaskFunction_t s_player_task = NULL;
static SemaphoreHandle_t s_decisions = NULL;   /* worker_state's lock */
static const char *s_why_it_exits = "";       /* only the player task uses it */
static TaskHandle_t s_task = NULL;             /* the running task; stale once it has exited */

/* "audio worker <event>: free_internal=… largest_internal=…" */
__attribute__((format(printf, 2, 3)))
static void log_ram(internal_ram_t ram, const char *event_format, ...)
{
    char event[96];
    va_list args;
    va_start(args, event_format);
    vsnprintf(event, sizeof(event), event_format, args);
    va_end(args);

    char line[160];
    snprintf(line, sizeof(line), "audio worker %s: free_internal=%u largest_internal=%u", event,
             (unsigned)ram.free, (unsigned)ram.largest);
    lifecycle_log(line);
}

static void lock_decisions(void *)
{
    xSemaphoreTake(s_decisions, portMAX_DELAY);
}

static void unlock_decisions(void *)
{
    xSemaphoreGive(s_decisions);
}

/* Lock held. It logs here, where the RAM before and after the stack is known; starts are rare. */
static bool start_task(void *)
{
    const internal_ram_t before = internal_ram_now();
    if (xTaskCreate(s_player_task, "app/play", AUDIO_WORKER_STACK_KB * 1024, NULL,
                    AUDIO_WORKER_PRIORITY, &s_task) != pdPASS) {
        log_ram(before, "can't start (no room for its %u KB stack, request dropped)",
                (unsigned)AUDIO_WORKER_STACK_KB);
        return false;
    }
    const internal_ram_t after = internal_ram_now();
    log_ram(after, "started (%+ld)", (long)after.free - (long)before.free);
    return true;
}

static void delete_task(void *)
{
    if (s_task) vTaskDelete(s_task);   /* never NULL here: vTaskDelete(NULL) would end the caller */
}

static bool post(void *, const void *request)
{
    return xQueueSend(s_requests, request, 0) == pdPASS;
}

static bool take(void *, void *request)
{
    return xQueueReceive(s_requests, request, 0) == pdPASS;
}

static size_t queued(void *)
{
    return uxQueueMessagesWaiting(s_requests);
}

static void drop_queued(void *)
{
    xQueueReset(s_requests);
}

static const worker_platform_t s_platform = {
    lock_decisions, unlock_decisions, start_task, delete_task, post, take, queued, drop_queued, NULL,
};
static worker_state_t s_worker = WORKER_STATE_STOPPED(&s_platform);

void audio_worker_init(QueueHandle_t requests, TaskFunction_t player_task)
{
    s_requests = requests;
    s_player_task = player_task;
    if (!s_decisions) s_decisions = xSemaphoreCreateMutex();
    if (!s_decisions) lifecycle_log("audio worker: no memory for its lock, audio is off");
}

bool audio_worker_send(const audio_params_t *request)
{
    if (!s_decisions || !s_requests || !s_player_task || !request) return false;
    const worker_request_result_t result = worker_request(&s_worker, request);
    return result == WORKER_POSTED || result == WORKER_STARTED;
}

bool audio_worker_wait(void)
{
    audio_params_t waiting;                         /* only looked at */
    for (;;) {
        if (worker_has_to_leave(&s_worker)) {
            s_why_it_exits = "for a pause";
            return false;
        }
        if (xQueuePeek(s_requests, &waiting, pdMS_TO_TICKS(AUDIO_WORKER_IDLE_S * 1000)) == pdPASS) return true;
        if (worker_idle_exit(&s_worker)) {
            s_why_it_exits = "after 10 s idle";
            return false;
        }
    }
}

bool audio_worker_take(audio_params_t *request)
{
    return worker_take(&s_worker, request);
}

void audio_worker_finished(void)
{
    worker_finished(&s_worker);
}

void audio_worker_exit(void)
{
    /* A task's own stack is freed after it is gone, so free_internal is still without it here. */
    log_ram(internal_ram_now(), "exits %s (its %u KB stack is freed next)", s_why_it_exits,
            (unsigned)AUDIO_WORKER_STACK_KB);
    vTaskDelete(NULL);
}

void audio_worker_stop(void)
{
    if (!s_decisions) return;
    if (worker_stop(&s_worker)) log_ram(internal_ram_now(), "stopped");
}

void audio_worker_pause(void)
{
    if (!s_decisions || !s_requests) return;
    audio_params_t nothing = {};
    nothing.event = APP_EVENT_RECOVER;
    worker_pause(&s_worker, &nothing);
}

void audio_worker_resume(void)
{
    if (s_decisions) worker_resume(&s_worker);
}

bool audio_worker_running(void)
{
    return s_decisions && worker_running(&s_worker);
}

bool audio_worker_is_working(void)
{
    return s_decisions && worker_is_working(&s_worker);
}

bool audio_worker_wait_until_done(uint32_t limit_ms)
{
    if (!audio_worker_is_working()) return true;
    const LockBreak unlocked(board_lock);
    const uint32_t started = millis();
    while (audio_worker_is_working()) {
        if (millis() - started >= limit_ms) return false;
        delay(2);
    }
    return true;
}

#endif /* ARDUINO */
