/**
 * @file  sample_probe.h
 * @brief How the tests use and watch the sample app. Only this app has it: no other app needs to be
 *        operated from outside.
 */
#pragma once

namespace sample {

/* What a person would do. */
class SampleControls {
public:
    virtual void push_page() = 0;
    virtual void enter_field() = 0;
    virtual void start_work() = 0;
    virtual void start_failing_work() = 0;
    virtual void tap_close() = 0;
    virtual const char *work_state() const = 0;     /* "idle", "busy", "done" or "failed" */

protected:
    ~SampleControls() = default;
};

/* Whoever opens the app gives it one that outlives it. */
class SampleProbe {
public:
    virtual void building(SampleControls &controls) = 0;    /* `controls` can be used until destroyed() */
    virtual void destroyed() = 0;
    virtual void note(const char *what) = 0;

protected:
    ~SampleProbe() = default;
};

}   // namespace sample
