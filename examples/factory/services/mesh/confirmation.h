/**
 * @file  confirmation.h
 * @brief The answer to a packet for this watch alone whose sender wants to know that it arrived, and sends it again until then.
 */
#pragma once

#include "channel_packet.h"
#include "node.h"

namespace mesh {

bool wants_confirmation(const ChannelPacket &packet, NodeNumber own);

/* For the packet with this number. What it says lies in memory that stays. */
DataMessage confirmation_of(uint32_t packet_id);

/* As far as the packet came and a little more, because the way back may be another one. `usual`: when nobody knows how far. */
uint8_t hops_back(const ChannelPacket &packet, uint8_t usual);

}   // namespace mesh
