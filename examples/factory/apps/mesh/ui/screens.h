/**
 * @file  screens.h
 * @brief The screen of the app, the same on every board.
 */
#pragma once

#include "apps/mesh/application/mesh_session.h"
#include "core/app/app_instance.h"

namespace mesh {

AppInstance create_mesh_screen(const MeshParts &parts);

}   // namespace mesh
