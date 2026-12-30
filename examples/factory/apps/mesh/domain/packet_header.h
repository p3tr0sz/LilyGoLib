/**
 * @file  packet_header.h
 * @brief The 16 bytes in front of every packet, which are never hidden: who sent it to whom, and how far it may go.
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

namespace mesh {

constexpr size_t LONGEST_PACKET = 255;
constexpr size_t HEADER_SIZE = 16;
constexpr size_t LONGEST_PAYLOAD = LONGEST_PACKET - HEADER_SIZE;

constexpr uint32_t EVERYBODY = 0xFFFFFFFF;          /* as `to` */
constexpr uint8_t MOST_HOPS = 7;

struct PacketHeader {
    uint32_t to, from, id;
    uint8_t hop_limit;          /* how many nodes may still pass it on; each one lowers it. 0 to MOST_HOPS */
    uint8_t hop_start;          /* what hop_limit was at first. 0: old firmware, which does not say */
    bool wants_ack;
    bool came_over_internet;    /* MQTT */
    uint8_t channel_hash;
    uint8_t next_hop;           /* last byte of the one node that is to pass it on. 0: any */
    uint8_t relayed_by;         /* last byte of the node that sent this copy */
};

void write_header(const PacketHeader &header, uint8_t *bytes);

/* Nothing: too short or too long for a packet, or from a sender that cannot be. */
std::optional<PacketHeader> read_header(const uint8_t *bytes, size_t length);

/* By how many nodes it was passed on. Nothing: it does not say, or what it says cannot be. */
std::optional<uint8_t> hops_taken(const PacketHeader &header);

}   // namespace mesh
