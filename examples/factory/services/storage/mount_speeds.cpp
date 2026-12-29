#include "mount_speeds.h"

#include <algorithm>

namespace {

/* No card gets a faster clock, whatever is asked for, so 40 and 25 MHz are the same try as this one. In the framework of the
 * watch: SD/src/sd_diskio.cpp:605 goes down to 25 MHz, and spiFrequencyToClockDiv() in esp32-hal-spi.c:1507 to a whole part
 * of the 80 MHz that the bus of each ESP32-S3 has (esp32-hal-cpu.c:151): the register is 0x00041001 for all three. */
constexpr uint32_t FASTEST_HZ = 20000000;
constexpr uint32_t FAST_TO_SLOW[] = { FASTEST_HZ, 10000000, 4000000, 1000000 };
static_assert(sizeof(FAST_TO_SLOW) / sizeof(FAST_TO_SLOW[0]) + 1 == CardMount::MOST_SPEEDS, "the usual one comes on top");

}   // namespace

MountSpeeds mount_speeds(uint32_t usual_hz)
{
    MountSpeeds speeds;
    if (usual_hz == 0) return speeds;
    const uint32_t first_hz = std::min(usual_hz, FASTEST_HZ);
    speeds.hz[speeds.count++] = first_hz;
    for (const uint32_t hz : FAST_TO_SLOW) {
        if (hz != first_hz) speeds.hz[speeds.count++] = hz;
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
