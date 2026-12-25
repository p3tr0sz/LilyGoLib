/**
 * @file  sim_lvgl_use.c
 * @brief Tells a test how much LVGL holds: bytes and blocks of its own memory, and its timers, about ten times a
 *        second, in the file named by SIM_LVGL_USE_FILE (tools/simulator_faults.mjs loads it into the unchanged
 *        simulator binary). LVGL's memory is one block of the program, so `heap` and `leaks` do not see into it.
 *
 * macOS only: the dynamic loader replaces SDL_PollEvent(), which LVGL calls from a timer of its own.
 */
#if defined(SIM_LVGL_USE_LIBRARY) && defined(__APPLE__)
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define EVERY_MS 100

/* As in LVGL's lv_mem.h. */
typedef struct {
    size_t total_size, free_cnt, free_size, free_biggest_size, used_cnt, max_used;
    uint8_t used_pct, frag_pct;
} lv_mem_monitor_t;

extern void lv_mem_monitor(lv_mem_monitor_t *monitor);
extern void *lv_timer_get_next(void *timer);
extern uint32_t SDL_GetTicks(void);
extern int SDL_PollEvent(void *event);

static void tell(void)
{
    const char *path = getenv("SIM_LVGL_USE_FILE");
    const int file = path ? open(path, O_WRONLY | O_CREAT, 0600) : -1;
    if (file < 0) return;
    lv_mem_monitor_t memory;
    lv_mem_monitor(&memory);
    int timers = 0;
    for (void *timer = lv_timer_get_next(NULL); timer; timer = lv_timer_get_next(timer)) timers++;
    char line[64];                                  /* always as long, so one write replaces all of it */
    const int length = snprintf(line, sizeof(line), "%12zu %8zu %6d\n", memory.total_size - memory.free_size,
                                memory.used_cnt, timers);
    pwrite(file, line, (size_t)length, 0);
    close(file);
}

static int telling_poll(void *event)
{
    static uint32_t last_ms;
    const uint32_t now_ms = SDL_GetTicks();
    if (now_ms - last_ms >= EVERY_MS) {
        last_ms = now_ms;
        tell();
    }
    return SDL_PollEvent(event);
}

__attribute__((used)) static const struct { const void *with; const void *what; } interpose_poll
    __attribute__((section("__DATA,__interpose"))) = { (const void *)telling_poll, (const void *)SDL_PollEvent };
#endif
