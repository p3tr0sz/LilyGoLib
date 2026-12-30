/**
 * @file  radio_plan.h
 * @brief How the nodes of a mesh talk, and where: nobody hears a node that uses another plan. So far there is one, LongFast in Europe.
 */
#pragma once

#include <cstdint>

namespace mesh {

struct Modem {
    uint16_t bandwidth_khz;
    uint8_t spreading_factor;
    uint8_t coding_rate;            /* 5 to 8, for 4/5 to 4/8 */
    uint8_t preamble_symbols;
    uint8_t sync_word;
};

struct Region {
    uint32_t from_khz, to_khz;
    uint8_t duty_cycle_percent;     /* how much of an hour one node may send, by law */
    int8_t most_power_dbm;
};

struct RadioPlan {
    Region region;
    Modem modem;
    uint32_t frequency_khz;
};

/* The region is divided into slots as wide as the modem needs. The name of the channel says which one is used. */
uint32_t slot_frequency_khz(const Region &region, const Modem &modem, const char *channel_name);

RadioPlan long_fast_in_europe();

}   // namespace mesh
