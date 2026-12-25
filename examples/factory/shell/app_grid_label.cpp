#include "app_grid_label.h"

#include <string.h>

namespace {

struct ShortName {
    const char *id;
    const char *name;
};

/* For the names wider than the narrowest cell there is, 60 px on a 240 px screen. A short form is the shown
 * name with letters left out, never another name for the app. */
constexpr ShortName SHORT_NAMES[] = {
    { "ble-scan", "BLE Scan" },
    { "clock-tools", "Clock" },
    { "display-test", "Display" },
    { "i2c-scan", "I2C Scan" },
    { "ir-recorder", "IR Record" },
    { "lorawan", "WAN" },
    { "max30102", "MAX" },
    { "music-eyes", "Eyes" },
    { "walkie-talkie", "Walkie" },
    { "wifi-analyzer", "Analyzer" },
    { "wifi-tools", "WiFiTools" },
};

}   // namespace

const char *app_short_name(const char *id)
{
    for (const ShortName &app : SHORT_NAMES) {
        if (strcmp(app.id, id) == 0) return app.name;
    }
    return nullptr;
}

const char *app_grid_label(const AppDescription &app, int32_t cell_width, TextWidth width_of)
{
    if (width_of(app.name) <= cell_width) return app.name;
    const char *short_name = app_short_name(app.id);
    return short_name ? short_name : app.name;
}
