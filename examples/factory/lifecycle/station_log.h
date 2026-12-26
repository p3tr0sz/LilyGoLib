/**
 * @file  station_log.h
 * @brief Which Wi-Fi lines are worth one of the few lines of the log. Away from its network the
 *        watch fails to join every 15 seconds; the log keeps 200 lines, and the first loss is the
 *        one that explains the others. So while the station is off its network every kind of
 *        failure is told once, and a join only when something new was told since the last one.
 *
 *   if (log.tell_failure(reason)) lifecycle_log(...);
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <bitset>

class StationLog {
public:
    /* Next to the driver's reasons, which are one byte. */
    static constexpr size_t no_result = 256, refused = 257;

    bool tell_failure(size_t reason);
    bool tell_join();
    unsigned back_on_the_network();          /* always told; returns the joins it took */
    void start_over();                       /* after a pause, or for another network */

private:
    std::bitset<refused + 1> told_;
    bool join_told_ = false;
    unsigned joins_ = 0;
};
