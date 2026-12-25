#include "app_buffers.h"

#include <string.h>
#include <utility>

const AppBuffer *AppBuffers::allocate(const AppBuffer *buffers, size_t count)
{
    free_all();
    for (size_t i = 0; i < count; i++) {
        void *const block = count_ < MOST ? zeroed_block(buffers[i]) : nullptr;
        if (!block) {
            free_all();
            return &buffers[i];
        }
        blocks_[count_++] = block;
    }
    return nullptr;
}

/* The last one first, so that the heap gets back the pieces in one. */
void AppBuffers::free_all()
{
    while (count_ > 0) heap_.give_back(std::exchange(blocks_[--count_], nullptr));
}

void *AppBuffers::buffer(size_t index) const
{
    return index < count_ ? blocks_[index] : nullptr;
}

void *AppBuffers::zeroed_block(const AppBuffer &buffer)
{
    if (buffer.bytes == 0) return nullptr;
    void *const block = heap_.take(buffer.bytes, buffer.kind);
    if (block) memset(block, 0, buffer.bytes);
    return block;
}
