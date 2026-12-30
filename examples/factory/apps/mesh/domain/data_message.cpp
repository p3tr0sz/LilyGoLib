#include "data_message.h"

#include "protobuf.h"

namespace mesh {

static constexpr uint32_t PORT = 1, PAYLOAD = 2, WANTS_RESPONSE = 3, ANSWER_TO = 6, EMOJI = 8, PERMISSIONS = 9;
static constexpr uint32_t MAY_GO_TO_INTERNET = 1, WANTS_RESPONSE_TOO = 2;      /* bits of PERMISSIONS */

size_t write_data(const DataMessage &message, uint8_t *buffer, size_t room)
{
    FieldWriter fields(buffer, room);
    fields.varint(PORT, message.port);
    fields.bytes(PAYLOAD, message.payload);
    if (message.wants_response) fields.varint(WANTS_RESPONSE, 1);
    if (message.answer_to) fields.fixed32(ANSWER_TO, message.answer_to);
    if (message.emoji) fields.fixed32(EMOJI, message.emoji);
    static_assert(!(WANTS_RESPONSE_TOO & MAY_GO_TO_INTERNET), "two meanings");
    fields.varint(PERMISSIONS, message.wants_response ? WANTS_RESPONSE_TOO : 0);    /* also as 0: that says no */
    return fields.size();
}

std::optional<DataMessage> read_data(std::string_view bytes)
{
    DataMessage message = {};
    FieldReader fields(bytes);
    for (Field field; fields.next(field);) {
        if (field.is(PORT, WireType::Varint)) message.port = static_cast<uint32_t>(field.value);
        if (field.is(PAYLOAD, WireType::Bytes)) message.payload = field.bytes;
        if (field.is(WANTS_RESPONSE, WireType::Varint)) message.wants_response |= field.value != 0;
        if (field.is(PERMISSIONS, WireType::Varint)) {
            message.has_permissions = true;
            message.wants_response |= (field.value & WANTS_RESPONSE_TOO) != 0;
        }
        if (field.is(ANSWER_TO, WireType::Fixed32)) message.answer_to = static_cast<uint32_t>(field.value);
        if (field.is(EMOJI, WireType::Fixed32)) message.emoji = static_cast<uint32_t>(field.value);
    }
    if (!fields.was_sound() || message.port == 0) return std::nullopt;
    return message;
}

}   // namespace mesh
