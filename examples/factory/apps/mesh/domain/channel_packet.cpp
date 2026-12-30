#include "channel_packet.h"

#include "packet_cipher.h"

namespace mesh {

size_t seal(const Channel &channel, PacketHeader header, const DataMessage &data, uint8_t *bytes)
{
    const size_t size = write_data(data, bytes + HEADER_SIZE, LONGEST_PAYLOAD);
    if (!size) return 0;
    header.channel_hash = channel_hash(channel);
    write_header(header, bytes);
    encrypt_or_decrypt(channel.key, header.from, header.id, bytes + HEADER_SIZE, size);
    return HEADER_SIZE + size;
}

std::optional<uint8_t> hops_of(const ChannelPacket &packet)
{
    const bool goes_no_further = packet.header.hop_start == 0 && packet.header.hop_limit == 0;
    if (goes_no_further && packet.data.has_permissions) return 0;
    return hops_taken(packet.header);
}

std::optional<ChannelPacket> open_packet(const Channel &channel, uint8_t *bytes, size_t length)
{
    const std::optional<PacketHeader> header = read_header(bytes, length);
    if (!header || header->channel_hash != channel_hash(channel)) return std::nullopt;
    uint8_t *const hidden = bytes + HEADER_SIZE;
    encrypt_or_decrypt(channel.key, header->from, header->id, hidden, length - HEADER_SIZE);
    const std::optional<DataMessage> data = read_data({ reinterpret_cast<const char *>(hidden), length - HEADER_SIZE });
    if (!data) return std::nullopt;
    return ChannelPacket{ *header, *data };
}

}   // namespace mesh
