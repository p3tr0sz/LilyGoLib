/**
 * @file  test_ring.h
 * @brief For tests: a LineRing with its block, and a clock that stands still until a test sets it.
 */
#pragma once

#include "tools/host_test.h"

#include "core/log/line_ring.h"

#include <atomic>
#include <cstdlib>
#include <memory>
#include <string>

inline std::atomic<uint32_t> &test_now_ms()
{
    static std::atomic<uint32_t> now_ms{0};
    return now_ms;
}
inline uint32_t test_clock() { return test_now_ms(); }

/* On a block of exactly its size, so that the address sanitizer sees a byte too many. */
class TestRing {
public:
    explicit TestRing(size_t text_bytes, uint32_t newest = 0)
        : ring(test_clock, newest), block_(malloc(LineRing::block_bytes(text_bytes)), free)
    {
        EXPECT_TRUE(ring.begin(block_.get(), LineRing::block_bytes(text_bytes)));
    }

    void add(const std::string &text) { ring.add(text.data(), text.size()); }
    void add_lines(uint32_t count)
    {
        for (uint32_t i = 0; i < count; i++) add("x");
    }

    LineRing ring;

private:
    std::unique_ptr<void, void (*)(void *)> block_;
};
