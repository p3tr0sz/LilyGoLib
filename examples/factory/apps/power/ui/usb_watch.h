/**
 * @file  usb_watch.h
 * @brief Tells a page again when ship mode becomes possible or not, as somebody plugs USB in or out while it is open.
 */
#pragma once

#include "core/app/app_instance.h"
#include "services/power/power.h"
#include "ui_kit/owned.h"

#include <functional>

namespace power {

/* The last member of the screen: `show` writes to its widgets. Nothing is asked in the dark, nor on a board that can always
 * switch off. */
class UsbWatch final : public PowerListener {
public:
    typedef std::function<void(bool can_shut_down)> Show;

    UsbWatch(const PowerSwitch &power, Show show) : power_(power), show_(std::move(show)) {}

    void start();                       /* shows it at once. Throws std::bad_alloc */
    void screen_off() override;
    void screen_on() override;

private:
    static constexpr uint32_t LOOK_EVERY_MS = 1000;

    void look() { show_(power_.can_shut_down()); }

    const PowerSwitch &power_;
    const Show show_;
    OwnedTimer timer_;
};

}   // namespace power
