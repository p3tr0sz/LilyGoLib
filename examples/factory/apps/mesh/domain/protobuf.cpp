#include "protobuf.h"

namespace mesh {

static constexpr int TYPE_BITS = 3;
static constexpr uint32_t HIGHEST_FIELD = (1u << 29) - 1;
static constexpr int MOST_VARINT_BITS = 64;

bool FieldReader::take_varint(uint64_t &value)
{
    value = 0;
    for (int shift = 0; shift < MOST_VARINT_BITS && !rest_.empty(); shift += 7) {
        const uint8_t byte = static_cast<uint8_t>(rest_.front());
        rest_.remove_prefix(1);
        value |= static_cast<uint64_t>(byte & 0x7F) << shift;
        if (!(byte & 0x80)) return true;
    }
    return false;
}

bool FieldReader::take_fixed(size_t size, uint64_t &value)
{
    if (rest_.size() < size) return false;
    value = 0;
    for (size_t i = 0; i < size; i++) value |= static_cast<uint64_t>(static_cast<uint8_t>(rest_[i])) << (8 * i);
    rest_.remove_prefix(size);
    return true;
}

bool FieldReader::take_bytes(std::string_view &bytes)
{
    uint64_t length;
    if (!take_varint(length) || length > rest_.size()) return false;
    bytes = rest_.substr(0, static_cast<size_t>(length));
    rest_.remove_prefix(static_cast<size_t>(length));
    return true;
}

bool FieldReader::take_value(Field &field)
{
    switch (field.type) {
    case WireType::Varint: return take_varint(field.value);
    case WireType::Fixed64: return take_fixed(8, field.value);
    case WireType::Bytes: return take_bytes(field.bytes);
    case WireType::Fixed32: return take_fixed(4, field.value);
    }
    return false;       /* groups, which nobody uses any more, or noise */
}

bool FieldReader::next(Field &field)
{
    if (!is_sound_ || rest_.empty()) return false;
    uint64_t tag;
    field = {};
    is_sound_ = take_varint(tag) && (tag >> TYPE_BITS) != 0 && (tag >> TYPE_BITS) <= HIGHEST_FIELD;
    if (!is_sound_) return false;
    field.number = static_cast<uint32_t>(tag >> TYPE_BITS);
    field.type = static_cast<WireType>(tag & ((1 << TYPE_BITS) - 1));
    is_sound_ = take_value(field);
    return is_sound_;
}

void FieldWriter::put(uint8_t byte)
{
    fits_ = fits_ && size_ < room_;
    if (fits_) buffer_[size_++] = byte;
}

void FieldWriter::put_varint(uint64_t value)
{
    for (; value > 0x7F; value >>= 7) put(static_cast<uint8_t>(value | 0x80));
    put(static_cast<uint8_t>(value));
}

void FieldWriter::put_tag(uint32_t number, WireType type)
{
    put_varint(static_cast<uint64_t>(number) << TYPE_BITS | static_cast<uint64_t>(type));
}

void FieldWriter::varint(uint32_t number, uint64_t value)
{
    put_tag(number, WireType::Varint);
    put_varint(value);
}

void FieldWriter::fixed32(uint32_t number, uint32_t value)
{
    put_tag(number, WireType::Fixed32);
    for (int i = 0; i < 4; i++) put(static_cast<uint8_t>(value >> (8 * i)));
}

void FieldWriter::bytes(uint32_t number, std::string_view value)
{
    put_tag(number, WireType::Bytes);
    put_varint(value.size());
    for (const char byte : value) put(static_cast<uint8_t>(byte));
}

}   // namespace mesh
