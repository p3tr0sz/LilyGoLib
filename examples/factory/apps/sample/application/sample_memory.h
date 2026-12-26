/**
 * @file  sample_memory.h
 * @brief The buffers the sample app declares, and what lies in them while it is open.
 */
#pragma once

#include "core/app/typed_buffer.h"

#include <cstdint>

namespace sample {

struct SampleMemory {
    static constexpr int32_t PICTURE_SIDE = 128;

    static constexpr TypedBuffer<uint8_t> READINGS = { 0, "readings", 4 * 1024, MemoryKind::Internal };
    static constexpr TypedBuffer<uint8_t> FILTER = { 1, "filter", READINGS.count, MemoryKind::Internal };
    static constexpr TypedBuffer<uint32_t> PICTURE = { 2, "picture", PICTURE_SIDE * PICTURE_SIDE, MemoryKind::Large };

    explicit SampleMemory(const AppMemory &memory)
        : readings(READINGS, memory), filter(FILTER, memory), picture(PICTURE, memory) {}

    BufferObjects<uint8_t> readings;
    BufferObjects<uint8_t> filter;
    BufferObjects<uint32_t> picture;        /* pixels, ARGB8888 */
};

}   // namespace sample
