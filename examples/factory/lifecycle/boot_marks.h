/**
 * @file  boot_marks.h
 * @brief Internal RAM after each step of start-up, so a build that boots with less shows where
 *        the memory went.
 *
 * setup() marks each step as it finishes; the marks are logged together once start-up is done
 * (the log is not ready during the first steps) and listed in GET /api/monitor ("boot").
 *
 *   boot 'display': 812 ms free_internal=143360 largest_internal=98304 (-20480 this step)
 */
#pragma once

#include "../core/memory/memory_probe.h"

#include <stddef.h>
#include <stdint.h>

#define BOOT_MARKS_MAX 12

typedef struct {
    const char *step;       /* a string literal: kept by pointer */
    uint32_t ms;            /* since power-on */
    internal_ram_t ram;     /* after the step */
} boot_mark_t;

/* The step just finished. Marks past BOOT_MARKS_MAX are dropped. UI thread. */
void boot_mark(const char *step, uint32_t ms);

/* One log line per mark, in order. */
void boot_marks_log(void);

/* The marks so far; returns how many. */
size_t boot_marks(const boot_mark_t **out);

/* Forget every mark. */
void boot_marks_clear(void);
