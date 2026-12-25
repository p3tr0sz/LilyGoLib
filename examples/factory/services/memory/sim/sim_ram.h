/**
 * @file  sim_ram.h
 * @brief What the simulator's made-up memory still has (memory_sim.cpp), for what takes a part of it.
 */
#pragma once

#include <cstddef>

/* false: internal RAM has no piece that large. */
bool sim_ram_take(size_t bytes);
void sim_ram_give_back(size_t bytes);

bool sim_psram_has_room(size_t bytes);
bool sim_psram_take(size_t bytes);
void sim_psram_give_back(size_t bytes);
