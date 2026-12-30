/**
 * @file  little_endian.h
 * @brief Numbers of 32 bits as they lie in packets: the lowest byte first.
 */
#pragma once

#include <cstdint>

namespace mesh {

inline void put_u32(uint8_t *bytes, uint32_t value)
{
    for (int i = 0; i < 4; i++) bytes[i] = static_cast<uint8_t>(value >> (8 * i));
}

inline uint32_t get_u32(const uint8_t *bytes)
{
    uint32_t value = 0;
    for (int i = 0; i < 4; i++) value |= static_cast<uint32_t>(bytes[i]) << (8 * i);
    return value;
}

}   // namespace mesh
