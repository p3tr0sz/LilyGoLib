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
    GNSS,
    Sensors,
    Media,          /* sound, games */
    Clock,
    Security,       /* watching for attacks, testing one's own equipment, keys and codes */
    Storage,        /* files and where they are */
    Tools,          /* what a person makes or runs: a terminal, scripts, a QR code */
    Hardware,       /* trying out a part of the board, or what is connected to it */
    System,         /* the watch itself: settings, battery, memory, help */
};

/* Every category, in the order of the app list until the person arranges it. */
constexpr AppCategory APP_CATEGORIES[] = {
    AppCategory::WiFi, AppCategory::Bluetooth, AppCategory::RF, AppCategory::IR, AppCategory::NFC,
    AppCategory::GNSS, AppCategory::Sensors, AppCategory::Media, AppCategory::Clock, AppCategory::Security,
    AppCategory::Storage, AppCategory::Tools, AppCategory::Hardware, AppCategory::System,
};
constexpr uint32_t APP_CATEGORY_COUNT = sizeof(APP_CATEGORIES) / sizeof(APP_CATEGORIES[0]);

/* As the app list shows it: "WiFi", "Bluetooth", ... It is also what the saved order of the categories holds, so another
 * name loses its place there. */
const char *app_category_name(AppCategory category);
