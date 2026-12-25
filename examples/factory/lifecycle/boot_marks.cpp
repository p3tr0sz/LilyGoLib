/**
 * @file  boot_marks.cpp
 * @brief Internal RAM after each step of start-up (boot_marks.h).
 */
#include "boot_marks.h"

#include "lifecycle_log.h"

#include <stdio.h>

static boot_mark_t s_marks[BOOT_MARKS_MAX];
static size_t s_count = 0;

void boot_mark(const char *step, uint32_t ms)
{
    if (s_count >= BOOT_MARKS_MAX) return;
    s_marks[s_count].step = step ? step : "";
    s_marks[s_count].ms = ms;
    s_marks[s_count].ram = internal_ram_now();
    s_count++;
}

void boot_marks_log(void)
{
    for (size_t i = 0; i < s_count; i++) {
        const boot_mark_t &m = s_marks[i];
        char line[144];
        int n = snprintf(line, sizeof(line), "boot '%s': %u ms free_internal=%u largest_internal=%u", m.step,
                         (unsigned)m.ms, (unsigned)m.ram.free, (unsigned)m.ram.largest);
        if (i > 0 && n > 0 && (size_t)n < sizeof(line)) {
            const long change = (long)m.ram.free - (long)s_marks[i - 1].ram.free;
            snprintf(line + n, sizeof(line) - (size_t)n, " (%+ld this step)", change);
        }
        lifecycle_log(line);
    }
}

size_t boot_marks(const boot_mark_t **out)
{
    if (out) *out = s_marks;
    return s_count;
}

void boot_marks_clear(void)
{
    s_count = 0;
}
