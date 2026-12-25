/**
 * @file  app_description.h
 * @brief What an app says about itself. Plain constant data next to the app's code; the registry
 *        only lists it (app_registry.h), and nothing of the app runs until it is opened.
 */
#pragma once

#include "app_buffer.h"
#include "app_category.h"
#include "app_closer.h"
#include "app_instance.h"

#include <stddef.h>

typedef struct app_resource app_resource_t;     /* lifecycle/app_resource.h */

/* What the shell gives an app when it opens. The two objects are valid until the app
 * is destroyed; the struct itself only during create(). */
struct AppContext {
    const AppMemory &memory;                    /* the buffers the description declares */
    AppCloser &closer;                          /* to ask to be closed */
};

enum class AppFrame : uint8_t {
    TitledPage,     /* the shell draws the title bar and the scrolling page; build() fills it */
    WholeScreen,    /* build() gets the bare screen */
};

struct AppDescription {
    const char *id;                             /* "ble-scan": permanent, never shown */
    const char *name;                           /* "BLE Scanner": may change */
    const char *summary;                        /* one line, for the list and Help */
    AppCategory category;
    const void *icon;                           /* an LVGL image source */
    AppInstance (*create)(const AppContext &context);   /* called only when the app opens */

    AppFrame frame = AppFrame::TitledPage;
    bool (*is_available)() = nullptr;           /* is it in this build, with its hardware? nullptr: always */
    const app_resource_t *const *resources = nullptr;   /* radios and services, NULL-terminated */
    const AppBuffer *buffers = nullptr;
    size_t buffer_count = 0;
    size_t min_free_internal = 0;               /* internal RAM that must be free to open, bytes */
    size_t min_largest_internal = 0;            /* and in one piece */
};
