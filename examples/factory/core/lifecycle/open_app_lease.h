/**
 * @file  open_app_lease.h
 * @brief The lease of the app that is open now: taken in ui_launch_app() before the app's setup
 *        runs, given back in menu_show() after the app's own cleanup (its back handler cleans up
 *        and then calls menu_show(), the one way out of every app).
 *
 * Only one app is open at a time, so there is one lease. Taking it while it holds something
 * gives the old resources back first; giving it back with nothing held does nothing.
 */
#pragma once

#include "app_resource.h"

/* `app` is the name the watch shows ("BLE Scanner"), for parts that say whom they work for. */
bool open_app_lease_take(const char *app, const app_resource_t *const *resources, resource_error_t *error);
void open_app_lease_return(void);

/* What the open app holds (NULL-terminated), or NULL. */
const app_resource_t *const *open_app_lease_held(void);

/* The app the lease is for, from the start of open_app_lease_take() (its parts see it while they
 * start) until open_app_lease_return() has given everything back; "" when none, or once a take
 * was refused. */
const char *open_app_lease_app(void);
