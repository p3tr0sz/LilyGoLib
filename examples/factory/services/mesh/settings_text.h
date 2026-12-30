/**
 * @file  settings_text.h
 * @brief What a person has chosen, as it stands in mesh.json:
 *        {"silent":true,"keep_listening":true,"long_name":"Anna's watch","short_name":"ANNA"}
 */
#pragma once

#include "node.h"
#include "text_file.h"

#include <optional>
#include <string>
#include <string_view>

namespace mesh {

/* Silent: the watch sends only what a person writes or asks. It neither says its name nor answers anybody. */
enum class Presence : uint8_t { Announced, Silent };

/* Always: also while the app is closed (background_mesh.h). */
enum class Listening : uint8_t { WhileOpen, Always };

struct Settings {
    NodeNames names;
    Presence presence;
    Listening listening;
};

std::string settings_text(const Settings &settings);

/* A name that is missing or damaged is the one made of `number`. Whether the watch was silent is not known of a text that was cut off
 * before that: then it is. */
Settings settings_in_text(std::string_view text, NodeNumber number);

/* What a person has chosen last. Nothing: there are settings, but they cannot be read. May throw std::bad_alloc. */
std::optional<Listening> listening_in(const TextFile &settings_file);

}   // namespace mesh
