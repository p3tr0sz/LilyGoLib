#include "to_phone.h"

#include "from_phone.h"
#include "phone_settings.h"

#include <cstring>

namespace mesh_phone {

using mesh::FieldWriter;

static constexpr uint32_t T_WATCH_ULTRA = 114;
static constexpr size_t LONGEST_USER = 100;

static std::string_view view_of(const uint8_t *bytes, size_t size) { return { reinterpret_cast<const char *>(bytes), size }; }

static uint32_t bits_of(float value)
{
    uint32_t bits;
    static_assert(sizeof(bits) == sizeof(value), "a float of 32 bits");
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

size_t write_from_radio(uint32_t number, Kind kind, std::string_view part, const Buffer &to)
{
    FieldWriter fields(to.bytes, to.room);
    fields.varint(1, number);
    fields.bytes(static_cast<uint32_t>(kind), part);
    return fields.size();
}

size_t write_everything_said(uint32_t number, uint32_t config_id, const Buffer &to)
{
    FieldWriter fields(to.bytes, to.room);
    fields.varint(1, number);
    fields.varint(static_cast<uint32_t>(Kind::EverythingSaid), config_id);
    return fields.size();
}

/* The device id is how the app knows the watch again when it gets another number. Without one it would begin anew. */
size_t write_my_info(mesh::NodeNumber number, const mesh::MacAddress &mac, size_t nodes, const Buffer &to)
{
    constexpr uint32_t NUMBER = 1, DEVICE_ID = 12, NODE_COUNT = 15;
    std::array<uint8_t, 16> device_id = { 'N', 'u', 'c', 'l', 'e', 'o', ' ', 'w', 'a', 't' };
    memcpy(device_id.data() + device_id.size() - mac.size(), mac.data(), mac.size());
    FieldWriter fields(to.bytes, to.room);
    fields.varint(NUMBER, number);
    fields.bytes(DEVICE_ID, view_of(device_id.data(), device_id.size()));
    fields.varint(NODE_COUNT, nodes);
    return fields.size();
}

size_t write_metadata(const Buffer &to)
{
    constexpr uint32_t VERSION = 1, ROLE = 7, HARDWARE = 9, LEFT_OUT_MODULES = 12;
    FieldWriter fields(to.bytes, to.room);
    fields.bytes(VERSION, PROTOCOL_VERSION);
    fields.varint(ROLE, CLIENT_MUTE);
    fields.varint(HARDWARE, T_WATCH_ULTRA);
    fields.varint(LEFT_OUT_MODULES, ALL_MODULES);
    return fields.size();
}

size_t write_queue_status(uint32_t packet_id, bool was_taken, const Buffer &to)
{
    constexpr uint32_t RESULT = 1, FREE = 2, SIZE = 3, PACKET_ID = 4;
    FieldWriter fields(to.bytes, to.room);
    fields.varint(RESULT, was_taken ? 0 : 1);
    fields.varint(FREE, was_taken ? mesh::Transmitter::MOST : 0);
    fields.varint(SIZE, mesh::Transmitter::MOST);
    fields.varint(PACKET_ID, packet_id);
    return fields.size();
}

namespace node_info {
constexpr uint32_t NUMBER = 1, USER = 2, SNR = 4, LAST_HEARD = 5, HOPS_AWAY = 9, IS_IGNORED = 11;
}

static size_t write_names(const mesh::Node &node, uint8_t *bytes, size_t room)
{
    constexpr uint32_t ID = 1, LONG_NAME = 2, SHORT_NAME = 3;
    mesh::NodeIdText id;
    mesh::write_node_id(node.number, id);
    FieldWriter fields(bytes, room);
    fields.bytes(ID, id);
    fields.bytes(LONG_NAME, node.names.long_name);
    fields.bytes(SHORT_NAME, node.names.short_name);
    return fields.size();
}

/* The app makes names of its own for a node that has said none. */
size_t write_node(const mesh::Node &node, uint32_t heard_at, const Buffer &to)
{
    FieldWriter fields(to.bytes, to.room);
    fields.varint(node_info::NUMBER, node.number);
    if (node.has_said_names) {
        uint8_t user[LONGEST_USER];
        fields.bytes(node_info::USER, view_of(user, write_names(node, user, sizeof(user))));
    }
    fields.fixed32(node_info::SNR, bits_of(node.snr_db));
    if (heard_at) fields.fixed32(node_info::LAST_HEARD, heard_at);
    if (node.hops) fields.varint(node_info::HOPS_AWAY, *node.hops);
    if (node.is_ignored) fields.varint(node_info::IS_IGNORED, 1);
    return fields.size();
}

size_t write_own_node(mesh::NodeNumber number, const mesh::NodeNames &names, const Buffer &to)
{
    uint8_t user[LONGEST_USER];
    FieldWriter fields(to.bytes, to.room);
    fields.varint(node_info::NUMBER, number);
    fields.bytes(node_info::USER, view_of(user, mesh::write_own_node_info(number, names, user, sizeof(user))));
    fields.varint(node_info::HOPS_AWAY, 0);
    return fields.size();
}

/* The public channel has no name there, and its key is the one byte that stands for the published one: so the app knows it. */
size_t write_channel(size_t place, const mesh::Channel *channel, const Buffer &to)
{
    constexpr uint32_t PLACE = 1, SETTINGS = 2, ROLE = 3, KEY = 2, NAME = 3, PRIMARY = 1, SECONDARY = 2;
    FieldWriter fields(to.bytes, to.room);
    fields.varint(PLACE, place);
    if (!channel) return fields.size();
    uint8_t bytes[80];
    FieldWriter settings(bytes, sizeof(bytes));
    if (mesh::is_public(*channel)) {
        settings.bytes(KEY, "\x01");
    } else {
        settings.bytes(KEY, view_of(channel->key.bytes.data(), channel->key.length));
        settings.bytes(NAME, channel->name);
    }
    fields.bytes(SETTINGS, view_of(bytes, settings.size()));
    fields.varint(ROLE, place == 0 ? PRIMARY : SECONDARY);
    return fields.size();
}

size_t write_packet(const PacketToPhone &packet, const Buffer &to)
{
    constexpr uint32_t FROM = 1, TO = 2, CHANNEL = 3, DECODED = 4, ID = 6, HEARD_AT = 7;
    uint8_t data[LONGEST_MESSAGE];
    const size_t size = mesh::write_data(packet.data, data, sizeof(data));
    if (!size) return 0;
    FieldWriter fields(to.bytes, to.room);
    fields.fixed32(FROM, packet.from);
    fields.fixed32(TO, packet.to);
    fields.varint(CHANNEL, packet.channel);
    fields.bytes(DECODED, view_of(data, size));
    fields.fixed32(ID, packet.id);
    if (packet.heard_at) fields.fixed32(HEARD_AT, packet.heard_at);
    return fields.size();
}

}   // namespace mesh_phone
