/**
 * @file  fake_shared_node.h
 * @brief What shared_node() gives in a test; the real one is made in wiring/mesh_wiring.cpp.
 */
#pragma once

#include "services/mesh/mesh.h"

namespace mesh {

extern SharedNode *s_shared_node;       /* nullptr: nobody may ask */

}   // namespace mesh
