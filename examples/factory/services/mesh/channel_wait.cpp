#include "channel_wait.h"

#include <algorithm>

namespace mesh {

static constexpr uint32_t SHORTEST_WINDOW_BITS = 3, LONGEST_WINDOW_BITS = 8;

/* As long as one look whether the channel is free, with switching the radio: 4.5 symbols and 7.6 ms. */
static uint32_t slot_ms(const Modem &modem)
{
    const uint32_t symbol_us = (1000u << modem.spreading_factor) / modem.bandwidth_khz;
    return (symbol_us * 9 / 2 + 7600 + 999) / 1000;
}

uint32_t wait_before_sending_ms(const Modem &modem, uint32_t times_busy, uint32_t random)
{
    const uint32_t bits = std::min(SHORTEST_WINDOW_BITS + std::min(times_busy, LONGEST_WINDOW_BITS), LONGEST_WINDOW_BITS);
    return (random & ((1u << bits) - 1)) * slot_ms(modem);
}

}   // namespace mesh
