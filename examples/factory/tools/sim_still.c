/**
 * @file  sim_still.c
 * @brief Freezes the simulator's clock and simulated sensor values, so two screenshots of the same
 *        screen are equal (tools/run_still_sim.sh loads it into the unchanged simulator binary).
 *
 * macOS only: the dynamic loader replaces these C library calls. The simulator's battery, speed
 * and satellite figures all come from rand(), its date and time from time().
 */
#if defined(SIM_STILL_LIBRARY) && defined(__APPLE__)
#include <stdlib.h>
#include <time.h>

#define STILL_EPOCH 1766743740   /* 2025-12-26 10:09:00 UTC */

static int still_rand(void) { return 42; }

static time_t still_time(time_t *out)
{
    if (out) *out = STILL_EPOCH;
    return STILL_EPOCH;
}

#define INTERPOSE(replacement, original)                                                   \
    __attribute__((used)) static const struct { const void *with; const void *what; }      \
        interpose_##original __attribute__((section("__DATA,__interpose"))) =              \
            { (const void *)replacement, (const void *)original }

INTERPOSE(still_rand, rand);
INTERPOSE(still_time, time);
#endif
