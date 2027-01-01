#include "stream_frames.h"

namespace mesh_phone {

static constexpr uint8_t FIRST = 0x94, SECOND = 0xC3;

void write_frame_header(size_t length, uint8_t *bytes)
{
    bytes[0] = FIRST;
    bytes[1] = SECOND;
    bytes[2] = static_cast<uint8_t>(length >> 8);
    bytes[3] = static_cast<uint8_t>(length);
}

std::optional<std::string_view> StreamFrames::take(uint8_t byte)
{
    switch (waits_) {
    case Waits::ForFirst:
        if (byte == FIRST) waits_ = Waits::ForSecond;
        break;
    case Waits::ForSecond:
        if (byte != FIRST) waits_ = byte == SECOND ? Waits::ForHighLength : Waits::ForFirst;
        break;
    case Waits::ForHighLength:
        length_ = static_cast<size_t>(byte) << 8;
        waits_ = Waits::ForLowLength;
        break;
    case Waits::ForLowLength:
        length_ |= byte;
        size_ = 0;
        waits_ = length_ > 0 && length_ <= message_.size() ? Waits::ForMessage : Waits::ForFirst;
        break;
    case Waits::ForMessage:
        message_[size_++] = byte;
        if (size_ < length_) break;
        waits_ = Waits::ForFirst;
        return std::string_view(reinterpret_cast<const char *>(message_.data()), length_);
    }
    return std::nullopt;
}

}   // namespace mesh_phone
