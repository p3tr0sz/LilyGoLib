/**
 * @file  typed_buffer.h
 * @brief Objects in a buffer that an app declares (app_buffer.h). One line says what lies in it, and both the
 *        declaration and the objects come from that line, so there is no cast and no size to match by hand.
 *
 *   inline constexpr TypedBuffer<FoundDevice> HEARD = { 0, "device list", 48, MemoryKind::Large };
 *   inline constexpr TypedBuffer<FoundDevice> SHOWN = { 1, "device list copy", 48, MemoryKind::Large };
 *
 *   static constexpr auto BUFFERS = declared_buffers(HEARD, SHOWN);     // <id>_app.cpp: BUFFERS.data(), BUFFERS.size()
 *
 *   BufferObjects<FoundDevice> heard_{ HEARD, context.memory };         // a member of the app
 */
#pragma once

#include "app_buffer.h"

#include <array>
#include <memory>
#include <new>

template <typename T> struct TypedBuffer {
    static constexpr size_t BLOCK_ALIGNMENT = 4;        /* of every declared buffer */

    size_t place;               /* among the buffers of the app, from 0 */
    const char *name;           /* for the refusal, see AppBuffer */
    size_t count;               /* objects */
    MemoryKind kind;

    /* With what is lost when the block does not start where a T may. */
    constexpr size_t bytes() const
    {
        const size_t lost = alignof(T) > BLOCK_ALIGNMENT ? alignof(T) - BLOCK_ALIGNMENT : 0;
        if (count > (SIZE_MAX - lost) / sizeof(T)) throw std::bad_array_new_length();
        return count * sizeof(T) + lost;
    }
};

struct BufferNotAtItsPlace {};

/* All buffers of an app, for its description. As a constexpr it does not compile when one is not at its place. */
template <typename... Ts>
constexpr std::array<AppBuffer, sizeof...(Ts)> declared_buffers(const TypedBuffer<Ts> &...buffers)
{
    size_t place = 0;
    for (const size_t stated : { buffers.place... }) {
        if (stated != place++) throw BufferNotAtItsPlace();
    }
    return { { { buffers.name, buffers.bytes(), buffers.kind }... } };
}

/* The objects of one buffer, made with T(). They are destroyed with this, so the app owns it and it goes before the
 * buffer does. */
template <typename T> class BufferObjects {
public:
    /* Throws std::bad_alloc when the app has no such buffer, and what T() throws; nothing is left then. */
    BufferObjects(const TypedBuffer<T> &buffer, const AppMemory &memory)
        : BufferObjects(memory.buffer(buffer.place), buffer.bytes(), buffer.count) {}

    /* In any block; std::bad_alloc also when they do not fit into its `bytes`. No objects need no block. */
    BufferObjects(void *block, size_t bytes, size_t count) : first_(first_in(block, bytes, count)), count_(count)
    {
        std::uninitialized_value_construct_n(first_, count_);
    }
    ~BufferObjects() { std::destroy_n(first_, count_); }
    BufferObjects(const BufferObjects &) = delete;
    BufferObjects &operator=(const BufferObjects &) = delete;

    size_t count() const { return count_; }
    T *data() { return first_; }                        /* nullptr when there are none */
    const T *data() const { return first_; }
    T &operator[](size_t index) { return first_[index]; }
    const T &operator[](size_t index) const { return first_[index]; }
    T *begin() { return first_; }
    T *end() { return first_ + count_; }
    const T *begin() const { return first_; }
    const T *end() const { return first_ + count_; }

private:
    static T *first_in(void *block, size_t bytes, size_t count)
    {
        if (count == 0) return nullptr;
        if (!block || count > bytes / sizeof(T) || !std::align(alignof(T), count * sizeof(T), block, bytes)) {
            throw std::bad_alloc();
        }
        return static_cast<T *>(block);
    }

    T *const first_;
    const size_t count_;
};
