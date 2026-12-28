/**
 * @file  memory_wiring.h
 * @brief Connects memory tracking (services/memory) to the log, the notifications and the app lifecycle, the
 *        same way for the watch and the simulator. Call it first thing, before anything can fail to allocate;
 *        then memory_tracking::poll() in every loop.
 */
#pragma once

void memory_tracking_connect(void);
