/**
 * @file  vibration_screen.h
 * @brief The only screen of the app: the effect of a tap, a button that plays it, and a note.
 */
#pragma once

#include "core/app/app_instance.h"
#include "services/haptics/haptics.h"

namespace vibration {

/* `haptics` and `note` must outlive the screen. */
std::unique_ptr<AppScreen> create_vibration_screen(Haptics &haptics, const char *note);

}   // namespace vibration
