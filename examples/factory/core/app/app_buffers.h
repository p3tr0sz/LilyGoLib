/**
 * @file  app_buffers.h
 * @brief The declared buffers (app_buffer.h) of the open app: allocated all or none, each freed once.
 */
#pragma once

#include "app_heap.h"

class AppBuffers final : public AppMemory {
public:
    static constexpr size_t MOST = 8;       /* of one app */

    explicit AppBuffers(AppHeap &heap) : heap_(heap) {}
    ~AppBuffers() { free_all(); }
    AppBuffers(const AppBuffers &) = delete;
    AppBuffers &operator=(const AppBuffers &) = delete;

    /* nullptr: all of them are there, zeroed. Otherwise the first that did not fit, and none is kept. */
    const AppBuffer *allocate(const AppBuffer *buffers, size_t count);

    /* Does nothing when there are none. */
    void free_all();

    void *buffer(size_t index) const override;

private:
    void *zeroed_block(const AppBuffer &buffer);

    AppHeap &heap_;
    void *blocks_[MOST] = {};               /* in the order of the declaration */
    size_t count_ = 0;
};
