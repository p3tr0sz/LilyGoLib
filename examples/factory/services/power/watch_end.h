/**
 * @file  watch_end.h
 * @brief The two ends of the watch that are not the same on a board and in the simulator. For power_switch_hal.cpp: everybody
 *        else has a PowerSwitch.
 */
#pragma once

/* It comes back only in the simulator, which counts it (sim_power_ends()). */
void restart_board();

/* Until the button that wakes the board. It comes back only when the board could not, and in the simulator, which counts it.
 * The display is lit again then. */
void put_board_to_sleep();
