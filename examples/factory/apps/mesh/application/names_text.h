/**
 * @file  names_text.h
 * @brief The names of this watch as they stand in mesh.json: {"long_name":"Anna's watch","short_name":"ANNA"}
 */
#pragma once

#include "apps/mesh/domain/node.h"

#include <string>
#include <string_view>

namespace mesh {

std::string names_text(const NodeNames &names);

/* A name that is missing or damaged is the one made of `number`. */
NodeNames names_in_text(std::string_view text, NodeNumber number);

}   // namespace mesh
