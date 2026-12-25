/**
 * @file  app_grid_label.h
 * @brief What stands under an app's icon in the icon grid, the launcher of boards without the watch UI.
 */
#pragma once

#include "core/app/app_description.h"

/* The width of a text in the font of the grid, in pixels. */
typedef int32_t (*TextWidth)(const char *text);

/* The app's name, or the short form of it where the whole name is wider than its cell. */
const char *app_grid_label(const AppDescription &app, int32_t cell_width, TextWidth width_of);

/* The short form of an app's name; nullptr for an app that has none. */
const char *app_short_name(const char *id);
