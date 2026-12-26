/**
 * @file  sim_ram.h
 * @brief What the simulator's made-up memory still has (memory_sim.cpp), for what takes a part of it.
 */
#pragma once

#include "../sim_psram.h"

/* false: internal RAM has no piece that large. */
bool sim_ram_take(size_t bytes);
void sim_ram_give_back(size_t bytes);

/* What LVGL and the declared buffers of apps lie in. */
SimPsram &sim_psram();
