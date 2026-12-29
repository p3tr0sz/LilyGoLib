/**
 * @file  buttons_esp.cpp
 * @brief The events of LilyGoLib, which come from instance.loop(): on the UI thread, before LVGL runs.
 */
#ifdef ARDUINO

#include "../buttons.h"

#include <LilyGoLib.h>

namespace {

ButtonListener s_listener = nullptr;

void button_cb(const DeviceEvent &event, void *)
{
    switch (instance.getButtonEventType(event)) {
    case BUTTON_EVENT_CLICK:        return s_listener(AppButton::Boot, ButtonPress::Click);
    case BUTTON_EVENT_DOUBLE_CLICK: return s_listener(AppButton::Boot, ButtonPress::DoubleClick);
    case BUTTON_EVENT_LONG_PRESSED: return s_listener(AppButton::Boot, ButtonPress::LongPress);
    default:                        return;
    }
}

void power_cb(const DeviceEvent &event, void *)
{
    switch (instance.getPMUEventType(event)) {
    case PMU_EVENT_KEY_CLICKED:      return s_listener(AppButton::Power, ButtonPress::Click);
    case PMU_EVENT_KEY_LONG_PRESSED: return s_listener(AppButton::Power, ButtonPress::LongPress);
    default:                         return;
    }
}

}   // namespace

void listen_to_buttons(ButtonListener listener)
{
    s_listener = listener;
    instance.onEvent(BUTTON_EVENT, button_cb);
    instance.onEvent(POWER_EVENT, power_cb);
}

#endif
