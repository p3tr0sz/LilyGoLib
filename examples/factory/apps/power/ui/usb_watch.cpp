#include "usb_watch.h"

namespace power {

void UsbWatch::start()
{
    look();
    if (power_.kind() != PowerOffKind::ShipMode) return;
    timer_ = ui_start_timer([](lv_timer_t *timer) { static_cast<UsbWatch *>(lv_timer_get_user_data(timer))->look(); },
                            LOOK_EVERY_MS, this);
}

void UsbWatch::screen_off()
{
    if (timer_) lv_timer_pause(timer_.get());
}

void UsbWatch::screen_on()
{
    if (!timer_) return;
    look();
    lv_timer_resume(timer_.get());
}

}   // namespace power
