/**
 * @file  protobuf.h
 * @brief The few parts of the Protocol Buffers wire format that the messages of the mesh use. What is read came over the radio, so
 *        it may be anything.
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace mesh {

enum class WireType : uint8_t { Varint = 0, Fixed64 = 1, Bytes = 2, Fixed32 = 5 };

struct Field {
    uint32_t number;
    WireType type;
    uint64_t value;             /* of all but Bytes */
    std::string_view bytes;     /* of Bytes: lies in what is read */

    bool is(uint32_t wanted, WireType wanted_type) const { return number == wanted && type == wanted_type; }
};

class FieldReader {
public:
    explicit FieldReader(std::string_view message) : rest_(message) {}

    /* false: that was the last one, or the rest makes no sense. */
    bool next(Field &field);

    /* Once next() was false: everything was read to the end. */
    bool was_sound() const { return is_sound_ && rest_.empty(); }

private:
    bool take_varint(uint64_t &value);
    bool take_fixed(size_t size, uint64_t &value);
    bool take_bytes(std::string_view &bytes);
    bool take_value(Field &field);

    std::string_view rest_;
    bool is_sound_ = true;
};

/* Into a buffer of the caller. Once something did not fit, nothing more is written and size() is 0. */
class FieldWriter {
public:
    FieldWriter(uint8_t *buffer, size_t room) : buffer_(buffer), room_(room) {}

    void varint(uint32_t number, uint64_t value);
    void fixed32(uint32_t number, uint32_t value);
    void bytes(uint32_t number, std::string_view value);

    size_t size() const { return fits_ ? size_ : 0; }

private:
    void put(uint8_t byte);
    void put_varint(uint64_t value);
    void put_tag(uint32_t number, WireType type);

    uint8_t *buffer_;
    size_t room_, size_ = 0;
    bool fits_ = true;
};

}   // namespace mesh
