/**
 * @file  settings_text.h
 * @brief What a person has chosen, as it stands in mesh.json: {"long_name":"Anna's watch","short_name":"ANNA","silent":true}
 */
#pragma once

#include "apps/mesh/domain/node.h"

#include <string>
#include <string_view>

namespace mesh {

/* Silent: the watch sends only what a person writes. It neither says its name nor answers anybody. */
enum class Presence : uint8_t { Announced, Silent };

struct Settings {
    NodeNames names;
    Presence presence;
};

std::string settings_text(const Settings &settings);

/* A name that is missing or damaged is the one made of `number`. */
Settings settings_in_text(std::string_view text, NodeNumber number);

}   // namespace mesh
