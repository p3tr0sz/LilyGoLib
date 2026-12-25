/**
 * @file  old_app_adapter.h
 * @brief Lets an app from before the app contract (an app_t) open like every other app.
 *
 * An old app builds its own page and ends itself: it cleans up in its back handler and then calls
 * menu_show(), so nothing is left to do when its instance is destroyed.
 */
#pragma once

#include "core/app/app_description.h"

typedef void (*app_func_t)(lv_obj_t *parent);

typedef struct {
    app_func_t setup_func_cb;
    app_func_t exit_func_cb;    /* called only when setup threw */
    void *user_data;
} app_t;

AppInstance open_old_app(const app_t &app);

/* A create() for a description, one per old app. */
template <app_t &App> AppInstance create_old_app(const AppContext &)
{
    return open_old_app(App);
}
