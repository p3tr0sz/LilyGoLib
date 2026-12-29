/**
 * @file      SensorLineWatch.h
 * @brief     Decides when the queue of a sensor is read that holds its signal line high while something waits in it.
 *
 * The rising edge of the line alone is not enough. An edge can be lost, in light sleep for example, and a read can fail: the
 * line then stays high, no other edge follows, and the sensor is silent for good. So a line that stays high is read again after
 * a pause, which grows as long as that does not help. What arrives while the queue is read needs no help: the line is low for
 * at least 10 us after each emptied queue (data sheet), so it rises again. No hardware in here. Tests:
 * tests/sensor_line_host_test.cpp.
 */
#pragma once

#include <stdint.h>

class SensorLineWatch
{
public:
    static constexpr uint32_t FIRST_PAUSE_MS = 20;      /**< A signal that is on its way comes first. */
    static constexpr uint32_t LONGEST_PAUSE_MS = 500;
    static constexpr uint32_t READS_UNTIL_STUCK = 10;   /**< About 3 s. */

    /** @brief The sensor is there. Before this nothing is read, whatever the line does. */
    void start();

    /**
     * @brief Ask in each pass of the loop.
     * @param hasSignal The line rose since the last pass.
     * @param isHigh    The line now.
     */
    bool isReadDue(bool hasSignal, bool isHigh, uint32_t nowMs);

    /**
     * @brief Tell after each read, also after one that failed.
     * @return true: the line has not been low for READS_UNTIL_STUCK reads. Said once, until it was low again.
     */
    bool isStuckAfterRead(bool isHigh, uint32_t nowMs);

private:
    void lineWasLow();
    void waitFrom(uint32_t nowMs);

    bool isStarted_ = false;
    bool isWaiting_ = false;
    uint32_t waitsSinceMs_ = 0;
    uint32_t pauseMs_ = FIRST_PAUSE_MS;
    uint32_t readsInVain_ = 0;
};
