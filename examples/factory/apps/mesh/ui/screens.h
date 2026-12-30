/**
 * @file  screens.h
 * @brief The screen of the app, the same on every board.
 */
#pragma once

#include "apps/mesh/application/screen_parts.h"
#include "core/app/app_instance.h"

namespace mesh {

AppInstance create_mesh_screen(const ScreenParts &parts);

}   // namespace mesh
