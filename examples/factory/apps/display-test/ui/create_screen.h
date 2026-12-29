/**
 * @file  create_screen.h
 * @brief The screens of the app, without LVGL's types, for its description. A board has one of them.
 */
#pragma once

#include "core/app/app_closer.h"
#include "core/app/app_instance.h"

namespace display_test {

/* For a watch that is touched: the name of the picture shows for two seconds. */
AppInstance create_caption_screen(AppCloser &closer);

/* For a small display, an encoder or keys: buttons on the picture, which can be hidden. */
AppInstance create_panel_screen(AppCloser &closer);

}   // namespace display_test
