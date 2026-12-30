#include "node_info.h"

#include "protobuf.h"
#include "readable_text.h"

namespace mesh {

static constexpr uint32_t ID = 1, LONG_NAME = 2, SHORT_NAME = 3, HARDWARE = 5, ROLE = 7, GETS_NO_MESSAGES = 9;
static constexpr uint32_t T_WATCH_ULTRA = 114;
static constexpr uint32_t CLIENT_MUTE = 1;          /* listens and talks, but passes nothing on */

size_t write_own_node_info(NodeNumber number, const NodeNames &names, uint8_t *buffer, size_t room)
{
    NodeIdText id;
    write_node_id(number, id);
    FieldWriter fields(buffer, room);
    fields.bytes(ID, id);
    fields.bytes(LONG_NAME, names.long_name);
    fields.bytes(SHORT_NAME, names.short_name);
    fields.varint(HARDWARE, T_WATCH_ULTRA);
    fields.varint(ROLE, CLIENT_MUTE);
    fields.varint(GETS_NO_MESSAGES, 1);
    return fields.size();
}

std::optional<NodeNames> read_node_info(std::string_view bytes, NodeNumber number)
{
    std::string_view long_name, short_name;
    FieldReader fields(bytes);
    for (Field field; fields.next(field);) {
        if (field.is(LONG_NAME, WireType::Bytes)) long_name = field.bytes;
        if (field.is(SHORT_NAME, WireType::Bytes)) short_name = field.bytes;
    }
    if (!fields.was_sound()) return std::nullopt;
    NodeNames names = names_by_number(number);
    if (!long_name.empty()) copy_readable(long_name, names.long_name, sizeof(names.long_name));
    if (!short_name.empty()) copy_readable(short_name, names.short_name, sizeof(names.short_name));
    return names;
}

}   // namespace mesh
