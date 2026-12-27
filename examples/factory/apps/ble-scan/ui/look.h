/**
 * @file  look.h
 * @brief The colours of this app, the same on every board.
 */
#pragma once

#include "apps/ble-scan/application/scan_status.h"
#include "apps/ble-scan/domain/signal_strength.h"

#include <lvgl.h>

namespace ble_scan {

lv_color_t color_of(SignalStrength strength);
lv_color_t color_of(Tone tone);

}   // namespace ble_scan
