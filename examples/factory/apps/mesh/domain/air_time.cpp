#include "air_time.h"

#include <algorithm>

namespace mesh {

/* In microseconds and whole numbers. The formula is the one of the data sheet of the SX1262, 6.1.4. */
static constexpr uint32_t SLOW_SYMBOL_US = 16380;       /* from there on two bits less in each symbol */
static constexpr uint32_t QUARTERS_OF_SYNC = 17;        /* 4.25 symbols after the preamble */

uint32_t air_time_ms(const Modem &modem, size_t length)
{
    const uint32_t symbol_us = (1000u << modem.spreading_factor) / modem.bandwidth_khz;
    const int bits_a_symbol = modem.spreading_factor - (symbol_us >= SLOW_SYMBOL_US ? 2 : 0);
    const int bits = 8 * static_cast<int>(length) - 4 * modem.spreading_factor + 8 + 16 + 20;
    const int in_a_block = 4 * bits_a_symbol;
    const int blocks = std::max(0, (bits + in_a_block - 1) / in_a_block);
    const uint32_t symbols = 8 + static_cast<uint32_t>(blocks) * modem.coding_rate;
    const uint32_t quarters = 4 * (modem.preamble_symbols + symbols) + QUARTERS_OF_SYNC;
    return (quarters * symbol_us / 4 + 999) / 1000;
}

}   // namespace mesh
