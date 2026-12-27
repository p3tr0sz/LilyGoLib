/**
 * @file  chip_total.h
 * @brief The sensor tells how many steps it counted since it started: from that to how many are new.
 */
#pragma once

#include <cstdint>
#include <optional>

class ChipTotal {
public:
    /* More at once are not walked but misread: they are ignored. */
    static constexpr uint32_t MOST_AT_ONCE = 200000;

    uint32_t new_steps(uint32_t total);

    /* After a time in which nobody asked: the next total says where it stands, and none of it is new. */
    void forget() { last_.reset(); }

private:
    std::optional<uint32_t> last_ = 0;      /* the start of the watch starts the sensor too */
};
