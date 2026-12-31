/**
 * @file  shown_texts.h
 * @brief Channels, messages and nodes in words: the lines of a list, and what stands on the page of one.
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

/* "3 new", or "" for none. */
typedef char NewCountText[16];
void write_new_count(size_t new_ones, NewCountText &text);

const char *channel_title(const Channel &channel);

/* `last`: what was said last on it, nullptr for nothing, and `who` said it. */
RowTexts channel_row(const Channel &channel, const Message *last, const NodeNames &who, size_t new_ones);

/* `who`: what the sender is called. */
RowTexts message_row(const Message &message, const NodeNames &who, TimeOfDay now);
RowTexts node_row(const Node &node, TimeOfDay now);

std::array<Detail, 3> message_details(const Message &message, const NodeNames &who, TimeOfDay now);
std::array<Detail, 6> node_details(const Node &node, TimeOfDay now);

/* nullptr: there is nothing to say about it. */
const char *why_not_sent(SendResult result);

/* Of the last packet. LongFast can still be read far below the noise, down to about -17 dB. */
enum class Reception : uint8_t { Good, Fair, Weak };
Reception reception_of(const Node &node);

}   // namespace mesh
