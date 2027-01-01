/**
 * @file  stream_frames.h
 * @brief Messages in a stream of bytes, as over TCP: each has 0x94 0xC3 and its length before it, the higher byte first.
 */
#pragma once

#include "from_phone.h"

#include <array>

namespace mesh_phone {

inline constexpr size_t FRAME_HEADER = 4;

void write_frame_header(size_t length, uint8_t *bytes);

class StreamFrames {
public:
    /* Something: with this byte a message is complete. It stays until the next byte. What is no message is passed over. */
    std::optional<std::string_view> take(uint8_t byte);

private:
    enum class Waits : uint8_t { ForFirst, ForSecond, ForHighLength, ForLowLength, ForMessage };

    Waits waits_ = Waits::ForFirst;
    size_t length_ = 0, size_ = 0;
    std::array<uint8_t, LONGEST_MESSAGE> message_ = {};
};

}   // namespace mesh_phone
