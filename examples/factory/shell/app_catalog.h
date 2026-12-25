/**
 * @file  app_catalog.h
 * @brief The apps of this watch: the one registry the app list, the watch face, Help and the web API
 *        read. Filled once at start-up, before the web server runs, and constant after that, so any
 *        task may read it.
 */
#pragma once

#include "core/app/app_registry.h"

/* Takes those of `apps` that this watch has. `log_error` gets one line for each that could not be
 * added although it should be there. */
void app_catalog_fill(const AppDescription *const *apps, size_t count, void (*log_error)(const char *line));

const AppRegistry &app_catalog();

/* An app by its id, its name or a name it had in older firmware; nullptr when this watch has none. */
const AppDescription *app_catalog_find(const char *id_or_name);

/* What a person calls the app; "" when this watch has none. */
const char *app_catalog_name(const char *id_or_name);
