/**
 * @file  watch_end_sim.cpp
 * @brief The simulator goes on after both and counts them, for GET /api/_dev/battery.
 */
#ifndef ARDUINO

#include "../power.h"
#include "../watch_end.h"

#include "hal_interface.h"

#include <atomic>

namespace {

/* The web server's thread reads them. */
std::atomic<uint32_t> s_sleeps { 0 }, s_restarts { 0 };

}   // namespace

void restart_board() { s_restarts++; }

void put_board_to_sleep()
{
    s_sleeps++;
    hw_sleep();
}

SimPowerEnds sim_power_ends()
{
    SimPowerEnds ends;
    ends.sleeps = s_sleeps;
    ends.restarts = s_restarts;
    return ends;
}

#endif /* !ARDUINO */
