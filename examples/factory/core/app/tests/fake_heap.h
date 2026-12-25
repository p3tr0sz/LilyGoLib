/**
 * @file  fake_heap.h
 * @brief A heap that runs out when the test says so, writes down what it gives and takes back, and fails the test
 *        when a block comes back twice or never.
 *
 * What is in a block is never 0, as in memory that was used before. A block given back is really freed, so the
 * address sanitizer sees whoever still uses it.
 */
#pragma once

#include "core/app/app_heap.h"
#include "tools/host_test.h"

#include <functional>
#include <map>
#include <new>
#include <string>

class FakeHeap final : public AppHeap {
public:
    ~FakeHeap()
    {
        if (!held_.empty()) host_test_fail(__FILE__, __LINE__, "a block was never given back");
    }

    internal_ram_t internal_ram() override
    {
        looks++;
        return ram;
    }

    bool has_large(size_t bytes) override { return bytes <= largest_large; }

    void *take(size_t bytes, MemoryKind kind) override
    {
        const std::string what = std::to_string(bytes) + (kind == MemoryKind::Internal ? " internal" : " large");
        void *const block = has_room(kind) ? operator new(bytes, std::nothrow) : nullptr;
        on_event((block ? "took " : "no room for ") + what);
        if (!block) return nullptr;
        memset(block, 0xA5, bytes);
        held_[block] = what;
        return block;
    }

    void give_back(void *block) override
    {
        const auto known = held_.find(block);
        if (known == held_.end()) return host_test_fail(__FILE__, __LINE__, "a block came back that was not taken");
        on_event("freed " + known->second);
        held_.erase(known);
        operator delete(block);
    }

    size_t held() const { return held_.size(); }

    internal_ram_t ram = { 100 * 1024, 100 * 1024 };    /* what it says; what it gives is below */
    size_t internal_blocks = SIZE_MAX;                  /* so many more fit */
    size_t large_blocks = SIZE_MAX;
    size_t largest_large = SIZE_MAX;                    /* what it says; blocks are given all the same */
    int looks = 0;                                      /* how often somebody asked how much there is */
    std::function<void(const std::string &)> on_event = [](const std::string &) {};

private:
    bool has_room(MemoryKind kind)
    {
        size_t &left = kind == MemoryKind::Internal ? internal_blocks : large_blocks;
        if (left == 0) return false;
        left--;
        return true;
    }

    std::map<void *, std::string> held_;
};
