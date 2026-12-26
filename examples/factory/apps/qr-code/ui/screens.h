/**
 * @file  screens.h
 * @brief The two forms of the app's screen; the description picks the one for the board. `watch` must
 *        outlive the screen.
 */
#pragma once

#include "apps/qr-code/domain/watch_info.h"
#include "core/app/app_instance.h"

namespace qr_code {

std::unique_ptr<AppScreen> create_picker_screen(const WatchInfo &watch);    /* no typing: pick what it holds */
std::unique_ptr<AppScreen> create_editor_screen(const WatchInfo &watch);    /* templates and a text field */

}   // namespace qr_code
