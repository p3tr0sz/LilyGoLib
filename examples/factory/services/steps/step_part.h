/**
 * @file  step_part.h
 * @brief The sensor that counts: esp/ and sim/ implement it. UI thread only, its reports too.
 */
#pragma once

#include <cstdint>

struct StepReport {
    uint32_t total;             /* since the sensor started, or was switched on */
    uint32_t seconds_ago;       /* 0 for one that did not wait */
};

class StepListener {
public:
    virtual void steps_reported(const StepReport &report) = 0;

protected:
    ~StepListener() = default;
};

class StepPart {
public:
    virtual bool is_ready() = 0;            /* false: there is none, or it is still being prepared */
    virtual bool switch_on(StepListener &listener) = 0;     /* false: it refused and is off */
    virtual void switch_off() = 0;
    virtual bool read_queue() = 0;          /* all that waits, before it returns; not only steps. false: some may still wait */

protected:
    ~StepPart() = default;
};

StepPart &step_part();
