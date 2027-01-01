/**
 * @file  screen_parts.h
 * @brief What the screen gets from outside.
 */
#pragma once

#include "services/mesh/mesh.h"

namespace mesh {

struct ScreenParts {
    MeshSession &session;
    NewTextsToAll &new_texts;
    Notice &notice;       /* for a person who does not look at it */
};

}   // namespace mesh
