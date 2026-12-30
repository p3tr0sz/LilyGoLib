/**
 * @file  duty_cycle.h
 * @brief How long this watch has sent within the last hour, so that it stays below what the law allows.
 *
 * Plain data of at most 64 bytes, because it has to outlive the app: whoever closes and opens it does not get a new hour.
 */
#pragma once

#include <array>
#include <cstdint>

namespace mesh {

class DutyCycle {
public:
    /* `now_ms`: of a clock that starts again at 0 after 49 days. One that jumps back forgets nothing. */
    void sent(uint32_t now_ms, uint32_t air_ms);

    /* Of the last hour, or up to five minutes more. */
    uint32_t used_ms(uint32_t now_ms);

    bool allows(uint32_t now_ms, uint32_t air_ms, uint8_t percent);

    /* Less than one of so many `parts` of that is used. */
    bool has_used_less(uint32_t now_ms, uint8_t percent, uint32_t parts);

private:
    static constexpr uint32_t PART_MS = 5 * 60 * 1000, HOUR_MS = 60 * 60 * 1000;
    static constexpr size_t PARTS = HOUR_MS / PART_MS + 1;      /* the hour, and the part that is running */

    void go_to(uint32_t now_ms);

    uint32_t part_began_ms_ = 0;
    std::array<uint32_t, PARTS> sent_ms_ = {};      /* the running part comes first */
};

}   // namespace mesh
