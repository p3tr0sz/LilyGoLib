/**
 * @file  loopback_revival.cpp
 * @brief Delivers the messages to itself that lwIP has forgotten (loopback_revival.h).
 */
#ifdef ARDUINO

#include "loopback_revival.h"

#include <lwip/netif.h>
#include <lwip/tcpip.h>

namespace {

constexpr uint64_t BETWEEN_LOOKS_US = 200 * 1000;

const void *first_in_queue()
{
    const struct netif *loopback = netif_find("lo0");
    return loopback ? loopback->loop_first : nullptr;
}

}  // namespace

bool LoopbackRevival::start()
{
    if (timer_) return true;
    esp_timer_create_args_t args = {};
    args.callback = on_timer;
    args.arg = this;
    args.name = "loopback";
    args.skip_unhandled_events = true;          /* one look after a sleep, not one for every 200 ms of it */
    if (esp_timer_create(&args, &timer_) != ESP_OK) return false;
    if (esp_timer_start_periodic(timer_, BETWEEN_LOOKS_US) == ESP_OK) return true;
    stop();
    return false;
}

void LoopbackRevival::stop()
{
    if (!timer_) return;
    esp_timer_stop(timer_);
    esp_timer_delete(timer_);
    timer_ = nullptr;
}

int LoopbackRevival::worth_telling()
{
    const int found = found_;
    if (found < 2 * told_) return 0;
    told_ = found;
    return found;
}

/* One look at a time: while lwIP's task is held up, they would fill its box. */
void LoopbackRevival::on_timer(void *revival)
{
    std::atomic<bool> &is_looking = static_cast<LoopbackRevival *>(revival)->is_looking_;
    if (is_looking.exchange(true)) return;
    if (tcpip_try_callback(look, revival) != ERR_OK) is_looking = false;
}

/* What waits now need not be forgotten: lwIP's own question can be in the box behind this look. A second look comes
 * behind it. If there is no place for that one, the message is delivered now, uncounted, which does no harm either way. */
void LoopbackRevival::look(void *revival)
{
    LoopbackRevival &self = *static_cast<LoopbackRevival *>(revival);
    self.waiting_ = first_in_queue();
    if (self.waiting_) {
        if (tcpip_try_callback(look_again, revival) == ERR_OK) return;
        netif_poll(netif_find("lo0"));
    }
    self.is_looking_ = false;
}

void LoopbackRevival::look_again(void *revival)
{
    LoopbackRevival &self = *static_cast<LoopbackRevival *>(revival);
    if (first_in_queue() == self.waiting_) {
        self.found_++;
        netif_poll(netif_find("lo0"));
    }
    self.is_looking_ = false;
}

#endif /* ARDUINO */
