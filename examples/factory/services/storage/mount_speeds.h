/**
 * @file  mount_speeds.h
 * @brief At which speeds of the bus a card is tried, and in which order.
 */
#pragma once

#include "storage.h"

struct MountSpeeds {
    std::array<uint32_t, CardMount::MOST_SPEEDS> hz{};
    size_t count = 0;
};

/* First the usual one of the board, then from fast to slow, each by the clock that the bus really gives; none twice.
 * usual_hz 0: no speed at all. */
MountSpeeds mount_speeds(uint32_t usual_hz);

/* Only the slowest of these. */
MountSpeeds lowest_mount_speed(uint32_t usual_hz);
