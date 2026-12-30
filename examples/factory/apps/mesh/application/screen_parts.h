/**
 * @file  screen_parts.h
 * @brief What the screen gets from outside.
 */
#pragma once

#include "services/mesh/mesh.h"

namespace mesh {

struct ScreenParts {
    MeshParts node;         /* without new_texts: the screen is told of them */
    NewTexts &notice;       /* for a person who does not look at it */
};

}   // namespace mesh
