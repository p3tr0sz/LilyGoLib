/**
 * @file  mesh_status.h
 * @brief The one line that says what the radio is doing.
 */
#pragma once

#include "services/mesh/mesh.h"

namespace mesh {

typedef char StatusText[80];

/* `channel_name`: at most 11 bytes, as everywhere in the mesh. */
void write_status(RadioState state, const RadioPlan &plan, const char *channel_name, StatusText &text);
bool is_problem(RadioState state);

}   // namespace mesh
