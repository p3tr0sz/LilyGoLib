/**
 * @file  screens.h
 * @brief The two forms of the app's screen; the description picks the one for the board.
 */
#pragma once

#include "core/app/app_instance.h"
#include "services/power/power.h"

namespace power {

/* Both arguments have to outlive the app. */
AppInstance create_watch_screen(const PowerSwitch &power, WatchLeaver &leaver);     /* three large rows */
AppInstance create_board_screen(const PowerSwitch &power, WatchLeaver &leaver);     /* with an explanation */

}   // namespace power
