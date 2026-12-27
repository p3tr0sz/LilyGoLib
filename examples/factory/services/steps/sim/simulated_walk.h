/**
 * @file  simulated_walk.h
 * @brief Steps for the simulator, which nobody carries around: POST /api/_dev/parts. UI thread only.
 */
#pragma once

#include <cstdint>

void walk_in_simulator(uint32_t steps);     /* not seen while the counter is off, as on the watch */
