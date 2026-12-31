/**
 * @file  channel_messages.h
 * @brief What a person is shown of one channel: its messages, without those of nodes that are ignored.
 */
#pragma once

#include "history.h"

#include <array>

namespace mesh {

typedef std::array<const Message *, Conversation::MOST> ShownMessages;

/* The newest first. Returns how many. */
size_t shown_messages(ChannelNumber channel, const History &history, ShownMessages &shown);

/* How many of them came since the page of the channel was last open. */
size_t new_messages(ChannelNumber channel, const History &history);

}   // namespace mesh
