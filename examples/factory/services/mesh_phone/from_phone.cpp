#include "from_phone.h"

namespace mesh_phone {

using mesh::Field;
using mesh::FieldReader;
using mesh::WireType;

namespace to_radio {
constexpr uint32_t PACKET = 1, WANT_CONFIG_ID = 3, DISCONNECT = 4, HEARTBEAT = 7;
}
namespace mesh_packet {
constexpr uint32_t TO = 2, CHANNEL = 3, DECODED = 4, ID = 6;
}
static constexpr uint32_t SESSION_PASSKEY = 101;       /* stands beside the wish in an admin message */

static std::optional<PhonePacket> read_packet(std::string_view bytes)
{
    PhonePacket packet = {};
    FieldReader fields(bytes);
    for (Field field; fields.next(field);) {
        if (field.is(mesh_packet::TO, WireType::Fixed32)) packet.to = static_cast<mesh::NodeNumber>(field.value);
        if (field.is(mesh_packet::CHANNEL, WireType::Varint)) packet.channel = static_cast<uint32_t>(field.value);
        if (field.is(mesh_packet::DECODED, WireType::Bytes)) packet.data = mesh::read_data(field.bytes);
        if (field.is(mesh_packet::ID, WireType::Fixed32)) packet.id = static_cast<uint32_t>(field.value);
    }
    return fields.was_sound() ? std::optional(packet) : std::nullopt;
}

/* Of several wishes the last one counts, as in every reader of this format. */
std::optional<FromPhone> read_from_phone(std::string_view message)
{
    FromPhone read = {};
    FieldReader fields(message);
    for (Field field; fields.next(field);) {
        if (field.is(to_radio::PACKET, WireType::Bytes)) {
            const std::optional<PhonePacket> packet = read_packet(field.bytes);
            if (!packet) return std::nullopt;
            read.wish = Wish::Packet;
            read.packet = *packet;
        }
        if (field.is(to_radio::WANT_CONFIG_ID, WireType::Varint)) {
            read.wish = Wish::Everything;
            read.config_id = static_cast<uint32_t>(field.value);
        }
        if (field.is(to_radio::DISCONNECT, WireType::Varint)) read.wish = Wish::Goodbye;
        if (field.is(to_radio::HEARTBEAT, WireType::Bytes)) read.wish = Wish::Heartbeat;
    }
    return fields.was_sound() ? std::optional(read) : std::nullopt;
}

std::optional<AdminMessage> read_admin(std::string_view payload)
{
    AdminMessage message = {};
    FieldReader fields(payload);
    for (Field field; fields.next(field);) {
        if (field.number != SESSION_PASSKEY) message = { field.number, field.value, field.bytes };
    }
    return fields.was_sound() ? std::optional(message) : std::nullopt;
}

}   // namespace mesh_phone
