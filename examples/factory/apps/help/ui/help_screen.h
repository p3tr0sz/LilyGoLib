/**
 * @file  help_screen.h
 * @brief The only screen of the app: a card for each app with its name and what it does.
 */
#pragma once

#include "core/app/app_instance.h"
#include "core/app/app_registry.h"

namespace help {

/* `apps` must outlive the screen. The cards are in its order. */
std::unique_ptr<AppScreen> create_help_screen(const AppRegistry &apps);

}   // namespace help
