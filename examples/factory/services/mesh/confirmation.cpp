#include "confirmation.h"

#include <algorithm>

namespace mesh {

static constexpr char NO_ERROR[] = { 3 << 3, 0 };           /* field 3 of Routing, the reason of an error: none */
static constexpr uint8_t HOPS_TO_SPARE = 2;

bool wants_confirmation(const ChannelPacket &packet, NodeNumber own)
{
    return packet.header.to == own && packet.header.wants_ack;
}

DataMessage confirmation_of(uint32_t packet_id)
{
    DataMessage message = { static_cast<uint32_t>(Port::Routing), { NO_ERROR, sizeof(NO_ERROR) }, false, 0 };
    message.answer_to = packet_id;
    return message;
}

/* An answer is confirmed only to the node that sent this copy, as others do it. */
uint8_t hops_back(const ChannelPacket &packet, uint8_t usual)
{
    if (packet.data.answer_to) return 0;
    const std::optional<uint8_t> hops = hops_of(packet);
    if (!hops) return usual;
    if (packet.header.hop_start == 0) return 0;
    if (*hops > usual) return *hops;
    return std::min<uint8_t>(static_cast<uint8_t>(*hops + HOPS_TO_SPARE), usual);
}

}   // namespace mesh
