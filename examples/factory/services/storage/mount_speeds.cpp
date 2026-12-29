#include "mount_speeds.h"

#include <algorithm>

namespace {

/* The driver runs at most at 25 MHz and the bus makes 20 MHz of that, so on an ESP32 with its bus at 80 MHz the first three
 * are the same try. They are kept as they were. */
constexpr uint32_t FAST_TO_SLOW[] = { 40000000, 25000000, 20000000, 10000000, 4000000, 1000000 };
static_assert(sizeof(FAST_TO_SLOW) / sizeof(FAST_TO_SLOW[0]) + 1 == CardMount::MOST_SPEEDS, "the usual one comes on top");

}   // namespace

MountSpeeds mount_speeds(uint32_t usual_hz)
{
    MountSpeeds speeds;
    if (usual_hz == 0) return speeds;
    speeds.hz[speeds.count++] = usual_hz;
    for (const uint32_t hz : FAST_TO_SLOW) {
        if (hz != usual_hz) speeds.hz[speeds.count++] = hz;
    }
    return speeds;
}

MountSpeeds lowest_mount_speed(uint32_t usual_hz)
{
    const MountSpeeds all = mount_speeds(usual_hz);
    MountSpeeds lowest;
    if (all.count == 0) return lowest;
    lowest.hz[0] = *std::min_element(all.hz.begin(), all.hz.begin() + all.count);
    lowest.count = 1;
    return lowest;
}
