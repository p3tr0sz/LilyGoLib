/**
 * @file  memory_snapshot.h
 * @brief A copy of everything the memory tracker knows, for reports: made on the UI thread, then read anywhere.
 */
#pragma once

#include "failure_ring.h"
#include "memory_probe.h"
#include "ram_history.h"
#include "ram_ledger.h"

#include <cstdint>
#include <vector>

/* A failed allocation with what was only known when the UI thread picked it up: up to a second later, or only once
 * there was memory again to write it down. */
struct MemoryFailure {
    AllocationFailure allocation;
    char app[32];              /* open then, "" for none */
    internal_ram_t ram;        /* free then, not at the moment of the failure */
};

struct MemorySnapshot {
    uint32_t uptime_s = 0;                   /* now, on the clock of the history */
    internal_ram_t now = {};
    std::vector<MemoryFailure> failures;     /* the last ones, oldest first */
    uint32_t dropped = 0;                    /* lost: they came too fast, or there was no memory for them */
    std::vector<AppRamRow> apps;             /* in the order they were first opened */
    std::vector<RamSample> history;          /* oldest first */
};
