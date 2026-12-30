/**
 * @file  channel_packet.h
 * @brief A whole packet of a channel: the header in front, and behind it the message, hidden with the key of the channel.
 */
#pragma once

#include "channel.h"
#include "data_message.h"
#include "packet_header.h"

namespace mesh {

struct ChannelPacket {
    PacketHeader header;
    DataMessage data;           /* lies in the bytes that were opened */
};

/* Into `bytes`, which has room for LONGEST_PACKET. The header gets the hash of the channel. Returns the size, 0 if it is too long. */
size_t seal(const Channel &channel, PacketHeader header, const DataMessage &data, uint8_t *bytes);

/* As hops_taken(), but it also knows a packet that was sent to go no further: current firmware always says how far. */
std::optional<uint8_t> hops_of(const ChannelPacket &packet);

/* Makes `bytes` readable in place. Nothing: it is not of this channel, or nothing that makes sense. */
std::optional<ChannelPacket> open_packet(const Channel &channel, uint8_t *bytes, size_t length);

}   // namespace mesh
