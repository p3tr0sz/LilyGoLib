/**
 * @file  sim_clock.c
 * @brief Lets a test move the simulator's clock on, so that a day of memory samples takes a minute
 *        (tools/simulator_faults.mjs loads it into the unchanged simulator binary).
 *
 * macOS only: the dynamic loader replaces these calls. The file named by SIM_CLOCK_FILE holds how many milliseconds
 * the clock is ahead. Animations and timers run by the same clock, so a jump ends them.
 */
#if defined(SIM_CLOCK_LIBRARY) && defined(__APPLE__)
#include <fcntl.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

extern uint32_t SDL_GetTicks(void);

static uint64_t ahead_ms(void)
{
    char text[32] = "";
    const char *path = getenv("SIM_CLOCK_FILE");
    const int file = path ? open(path, O_RDONLY) : -1;
    if (file < 0) return 0;
    const ssize_t length = read(file, text, sizeof(text) - 1);
    close(file);
    return length > 0 ? strtoull(text, NULL, 10) : 0;
}

static uint32_t moved_ticks(void)
{
    return SDL_GetTicks() + (uint32_t)ahead_ms();
}

/* std::chrono::steady_clock, by which the simulator dates a failed allocation. */
static int moved_clock_gettime(clockid_t clock, struct timespec *out)
{
    const int result = clock_gettime(clock, out);
    if (clock == CLOCK_MONOTONIC_RAW && result == 0) out->tv_sec += (time_t)(ahead_ms() / 1000);
    return result;
}

#define INTERPOSE(replacement, original)                                                   \
    __attribute__((used)) static const struct { const void *with; const void *what; }      \
        interpose_##original __attribute__((section("__DATA,__interpose"))) =              \
            { (const void *)replacement, (const void *)original }

INTERPOSE(moved_ticks, SDL_GetTicks);
INTERPOSE(moved_clock_gettime, clock_gettime);
#endif
