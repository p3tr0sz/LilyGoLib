/**
 * @file  app_category.h
 * @brief The fixed list of app categories. An app names its own; the shell picks order and colour.
 */
#pragma once

#include <stdint.h>

enum class AppCategory : uint8_t {
    WiFi,
    Bluetooth,
    RF,
    IR,
    NFC,
    USB,
    GNSS,
    Sensors,
    Media,
    Clock,
    Security,
    Tools,
};

/* As the app list shows it: "WiFi", "Bluetooth", ... */
const char *app_category_name(AppCategory category);
