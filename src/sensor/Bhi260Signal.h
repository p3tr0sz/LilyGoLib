/**
 * @file      Bhi260Signal.h
 * @brief     Connects the signal line of the BHI260AP and reads its queue when something waits in it.
 */
#pragma once

#include <ImuDrv.hpp>

#include "SensorLineWatch.h"

class Bhi260Signal
{
public:
    typedef void (*Log)(const char *line);

    explicit Bhi260Signal(SensorBHI260AP &sensor) : sensor_(sensor) {}
    Bhi260Signal(const Bhi260Signal &) = delete;
    Bhi260Signal &operator=(const Bhi260Signal &) = delete;

    /** @brief Where failures are told, each once until it works again. Set it before begin(). */
    void logTo(Log log);

    /**
     * @brief After sensor.begin(), and before anybody else may use the sensor.
     * @param onRise Runs in the interrupt when the line rises. It has to lead to poll(true).
     */
    void begin(void (*onRise)());

    /**
     * @brief In each pass of the loop.
     * @param hasSignal The line rose since the last pass.
     * @return true if the queue was read.
     */
    bool poll(bool hasSignal);

private:
    void giveEachEntryASize();
    void keepAnswersOffTheLine();
    void logFailure();

    SensorBHI260AP &sensor_;
    SensorLineWatch line_;
    Log log_ = nullptr;
    bool isFailureTold_ = false;
};
