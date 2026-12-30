/**
 * @file  shown_texts.h
 * @brief Messages and nodes in words: the lines of a list, and what stands on the page of one.
 */
#pragma once

#include "services/mesh/mesh.h"

#include <array>
#include <optional>

namespace mesh {

struct RowTexts {
    char title[sizeof(Message::text)];
    char detail[64];
    char value[16];             /* "" for none */
};

struct Detail {
    const char *title;
    char value[48];
};

/* `who`: what the sender is called. */
RowTexts message_row(const Message &message, const NodeNames &who, TimeOfDay now);
RowTexts node_row(const Node &node, TimeOfDay now);

std::array<Detail, 3> message_details(const Message &message, const NodeNames &who, TimeOfDay now);
std::array<Detail, 6> node_details(const Node &node, TimeOfDay now);

/* Of the last packet. LongFast can still be read far below the noise, down to about -17 dB. */
enum class Reception : uint8_t { Good, Fair, Weak };
Reception reception_of(const Node &node);

}   // namespace mesh
