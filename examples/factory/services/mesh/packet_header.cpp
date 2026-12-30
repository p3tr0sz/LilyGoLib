#include "packet_header.h"

#include "little_endian.h"

namespace mesh {

static constexpr uint8_t HOP_LIMIT = 0x07, WANTS_ACK = 0x08, CAME_OVER_INTERNET = 0x10;
static constexpr int HOP_START_SHIFT = 5;

void write_header(const PacketHeader &header, uint8_t *bytes)
{
    put_u32(bytes, header.to);
    put_u32(bytes + 4, header.from);
    put_u32(bytes + 8, header.id);
    bytes[12] = static_cast<uint8_t>((header.hop_limit & HOP_LIMIT) | (header.wants_ack ? WANTS_ACK : 0)
                                     | (header.came_over_internet ? CAME_OVER_INTERNET : 0)
                                     | (header.hop_start << HOP_START_SHIFT));
    bytes[13] = header.channel_hash;
    bytes[14] = header.next_hop;
    bytes[15] = header.relayed_by;
}

std::optional<PacketHeader> read_header(const uint8_t *bytes, size_t length)
{
    if (length < HEADER_SIZE || length > LONGEST_PACKET) return std::nullopt;
    PacketHeader header;
    header.to = get_u32(bytes);
    header.from = get_u32(bytes + 4);
    header.id = get_u32(bytes + 8);
    header.hop_limit = bytes[12] & HOP_LIMIT;
    header.hop_start = static_cast<uint8_t>(bytes[12] >> HOP_START_SHIFT);
    header.wants_ack = bytes[12] & WANTS_ACK;
    header.came_over_internet = bytes[12] & CAME_OVER_INTERNET;
    header.channel_hash = bytes[13];
    header.next_hop = bytes[14];
    header.relayed_by = bytes[15];
    if (header.from == 0 || header.from == EVERYBODY) return std::nullopt;
    return header;
}

std::optional<uint8_t> hops_taken(const PacketHeader &header)
{
    if (header.hop_start == 0 || header.hop_limit > header.hop_start) return std::nullopt;
    return static_cast<uint8_t>(header.hop_start - header.hop_limit);
}

}   // namespace mesh
