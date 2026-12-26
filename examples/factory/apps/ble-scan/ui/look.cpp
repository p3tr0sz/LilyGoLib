#include "look.h"

#include "ui_kit/theme.h"

namespace ble_scan {

lv_color_t color_of(SignalStrength strength)
{
    switch (strength) {
    case SignalStrength::Strong:   return lv_color_hex(0x00D4AA);
    case SignalStrength::Good:     return lv_color_hex(0xFFB800);
    case SignalStrength::Weak:     return lv_color_hex(0xFF6B35);
    case SignalStrength::VeryWeak: break;
    }
    return lv_color_hex(0x777777);
}

lv_color_t color_of(Tone tone)
{
    switch (tone) {
    case Tone::Good:    return UI_COLOR_ACCENT;
    case Tone::Warning: return UI_COLOR_WARNING;
    case Tone::Error:   return UI_COLOR_ERROR;
    case Tone::Quiet:   break;
    }
    return UI_COLOR_TEXT_SECONDARY;
}

}   // namespace ble_scan
