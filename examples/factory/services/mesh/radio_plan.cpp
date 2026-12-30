#include "radio_plan.h"

#include "channel.h"

namespace mesh {

/* docs/mesh-roadmap.md, "Protocol reference". */
static constexpr Region EUROPE_868 = { 869400, 869650, 10, 27 };
static constexpr Modem LONG_FAST = { 250, 11, 5, 16, 0x2B };

/* djb2, all 32 bits of it. */
static uint32_t name_hash(const char *name)
{
    uint32_t hash = 5381;
    for (; *name; name++) hash = hash * 33 + static_cast<uint8_t>(*name);
    return hash;
}

uint32_t slot_frequency_khz(const Region &region, const Modem &modem, const char *channel_name)
{
    const uint32_t slots = (region.to_khz - region.from_khz) / modem.bandwidth_khz;
    const uint32_t slot = slots ? name_hash(channel_name) % slots : 0;
    return region.from_khz + modem.bandwidth_khz / 2 + slot * modem.bandwidth_khz;
}

RadioPlan long_fast_in_europe()
{
    return { EUROPE_868, LONG_FAST, slot_frequency_khz(EUROPE_868, LONG_FAST, public_channel().name) };
}

}   // namespace mesh
