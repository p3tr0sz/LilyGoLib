#include "phone_voice.h"

#include "phone_settings.h"

namespace mesh_phone {

static constexpr size_t LONGEST_PART = LONGEST_MESSAGE - 16;       /* without the number and the kind around it */

namespace {

/* A part while it is written. */
struct Part {
    uint8_t bytes[LONGEST_PART];
    Buffer buffer() { return { bytes, sizeof(bytes) }; }
    std::string_view view(size_t size) const { return { reinterpret_cast<const char *>(bytes), size }; }
};

}   // namespace

const mesh::Channel *channel_at(const mesh::MeshSession &node, size_t place)
{
    return place < node.channels().size() ? &node.channels()[place] : nullptr;
}

size_t PhoneVoice::say(Kind kind, std::string_view part, uint8_t *to)
{
    return write_from_radio(++number_, kind, part, { to, LONGEST_MESSAGE });
}

size_t PhoneVoice::say_all_was_said(uint32_t config_id, uint8_t *to)
{
    return write_everything_said(++number_, config_id, { to, LONGEST_MESSAGE });
}

size_t PhoneVoice::say_my_info(uint8_t *to)
{
    Part part;
    return say(Kind::MyInfo, part.view(write_my_info(node_.number(), node_.mac(), node_.nodes().count() + 1, part.buffer())), to);
}

size_t PhoneVoice::say_metadata(uint8_t *to)
{
    Part part;
    return say(Kind::Metadata, part.view(write_metadata(part.buffer())), to);
}

size_t PhoneVoice::say_channel(size_t place, uint8_t *to)
{
    Part part;
    return say(Kind::Channel, part.view(write_channel(place, channel_at(node_, place), part.buffer())), to);
}

size_t PhoneVoice::say_config(uint32_t kind, uint8_t *to)
{
    Part part;
    return say(Kind::Config, part.view(write_config(kind, node_.plan(), part.buffer())), to);
}

size_t PhoneVoice::say_module_config(uint32_t kind, uint8_t *to)
{
    Part part;
    return say(Kind::ModuleConfig, part.view(write_module_config(kind, part.buffer())), to);
}

size_t PhoneVoice::say_own_node(uint8_t *to)
{
    Part part;
    return say(Kind::NodeInfo, part.view(write_own_node(node_.number(), node_.names(), part.buffer())), to);
}

size_t PhoneVoice::say_node(const mesh::Node &node, uint8_t *to)
{
    Part part;
    return say(Kind::NodeInfo, part.view(write_node(node, clock_.utc_of(node.heard_at), part.buffer())), to);
}

size_t PhoneVoice::say_queue_status(uint32_t packet_id, bool was_taken, uint8_t *to)
{
    Part part;
    return say(Kind::QueueStatus, part.view(write_queue_status(packet_id, was_taken, part.buffer())), to);
}

size_t PhoneVoice::say_text(const mesh::Message &message, uint8_t *to)
{
    const mesh::NodeNumber receiver = message.delivery == mesh::Delivery::HeardAlone ? node_.number() : mesh::EVERYBODY;
    const mesh::DataMessage data = { static_cast<uint32_t>(mesh::Port::Text), message.text, false, 0 };
    Part part;
    return say(Kind::Packet, part.view(write_packet({ message.from, receiver, message.id, message.channel, clock_.utc_of(message.at), data },
                                                    part.buffer())), to);
}

size_t PhoneVoice::say_to_itself(uint32_t packet_id, uint32_t port, std::string_view payload, uint8_t *to)
{
    mesh::DataMessage data = { port, payload, false, 0 };
    data.answer_to = packet_id;
    Part part;
    return say(Kind::Packet, part.view(write_packet({ node_.number(), node_.number(), number_ + 1, mesh::PUBLIC_CHANNEL, 0, data },
                                                    part.buffer())), to);
}

size_t PhoneVoice::say_outcome(uint32_t packet_id, RoutingError error, uint8_t *to)
{
    constexpr uint32_t REASON = 3;
    uint8_t bytes[8];
    mesh::FieldWriter fields(bytes, sizeof(bytes));
    fields.varint(REASON, static_cast<uint32_t>(error));            /* also as 0: that says that all is well */
    return say_to_itself(packet_id, static_cast<uint32_t>(mesh::Port::Routing),
                         { reinterpret_cast<const char *>(bytes), fields.size() }, to);
}

size_t PhoneVoice::say_admin(uint32_t packet_id, uint32_t kind, std::string_view part, uint8_t *to)
{
    Part admin;
    mesh::FieldWriter fields(admin.bytes, sizeof(admin.bytes));
    fields.bytes(kind, part);
    return say_to_itself(packet_id, ADMIN_PORT, admin.view(fields.size()), to);
}

}   // namespace mesh_phone
