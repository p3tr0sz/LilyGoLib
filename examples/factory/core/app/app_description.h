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
#include <stdint.h>

typedef struct app_resource app_resource_t;     /* core/lifecycle/app_resource.h */
class AppRegistry;                              /* app_registry.h */

/* What the shell gives an app when it opens. The three objects are valid until the app
 * is destroyed; the struct itself only during create(). */
struct AppContext {
    const AppMemory &memory;                    /* the buffers the description declares */
    AppCloser &closer;                          /* to ask to be closed */
    const AppRegistry &installed;               /* the apps of this watch, for Help: to show, not to open */
};

/* The page build() gets. The shell makes it and deletes it, and back works the same on both kinds: the
 * swipe, or the board's back key or encoder. */
enum class AppFrame : uint8_t {
    TitledPage,     /* a title bar, and a page that scrolls */
    WholeScreen,    /* the whole screen, black: no bar, title, margin or scrolling */
    OldApp,         /* no page: an app from before this contract makes and deletes its own */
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
    const AppBuffer *buffers = nullptr;         /* what is wrong with them: memory_declaration.h */
    size_t buffer_count = 0;
    /* Internal RAM that must be free to open, in bytes, and in one piece; 0: not checked. Looked at after the
     * resources are taken and before the buffers: what Bluetooth takes is not part of it, the buffers are. */
    size_t min_free_internal = 0;
    size_t min_largest_internal = 0;
};
