/**
 * @file  fake_app_memory.h
 * @brief The declared buffers of an app without the shell. Each is exactly as large as declared, so the address
 *        sanitizer sees whoever goes past its end.
 */
#pragma once

#include "core/app/app_buffer.h"

#include <cstddef>
#include <memory>
#include <vector>

class FakeAppMemory final : public AppMemory {
public:
    FakeAppMemory(const AppBuffer *buffers, size_t count)
    {
        for (size_t i = 0; i < count; i++) blocks_.push_back(std::make_unique<std::byte[]>(buffers[i].bytes));
    }

    /* What declared_buffers() made. */
    template <typename Buffers>
    explicit FakeAppMemory(const Buffers &buffers) : FakeAppMemory(buffers.data(), buffers.size()) {}

    void *buffer(size_t index) const override { return index < blocks_.size() ? blocks_[index].get() : nullptr; }

private:
    std::vector<std::unique_ptr<std::byte[]>> blocks_;
};
