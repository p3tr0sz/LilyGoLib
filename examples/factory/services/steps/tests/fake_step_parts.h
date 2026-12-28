/**
 * @file  fake_step_parts.h
 * @brief A watch that is carried around: its sensor, its clock and its files do what a test says.
 */
#pragma once

#include "kept.h"
#include "services/steps/background_steps.h"

#include <vector>

constexpr int64_t AN_HOUR = 60 * 60, A_DAY = 24 * AN_HOUR;
constexpr int64_t SUNDAY = 20450 * A_DAY;                   /* 2025-12-28, at midnight */
constexpr int64_t MONDAY = SUNDAY + A_DAY;

class FakeStepPart final : public StepPart {
public:
    bool is_ready() override { return ready; }

    bool switch_on(StepListener &listener) override
    {
        times_asked++;
        listener_ = refuses ? nullptr : &listener;
        return !refuses;
    }

    void switch_off() override { listener_ = nullptr; }

    bool read_queue() override
    {
        times_read++;
        if (failing_reads > 0) {
            failing_reads--;
            return false;
        }
        for (const StepReport &report : std::vector<StepReport>(std::move(queue))) {
            if (listener_) listener_->steps_reported(report);
        }
        queue.clear();
        return true;
    }

    bool is_on() const { return listener_ != nullptr; }
    void walk(uint32_t steps)
    {
        if (!listener_) return;
        total += steps;
        listener_->steps_reported({ total, 0 });
    }
    void walk_asleep(uint32_t steps, int64_t seconds_ago)
    {
        if (!listener_) return;
        total += steps;
        queue.push_back({ total, static_cast<uint32_t>(seconds_ago) });
    }

    bool ready = true, refuses = false;
    int times_asked = 0, times_read = 0, failing_reads = 0;
    uint32_t total = 0;
    std::vector<StepReport> queue;

private:
    StepListener *listener_ = nullptr;
};

class FakeStepStore final : public StepStore {
public:
    KeptDays days() override { return saved; }

    bool save_days(const KeptDays &days) override
    {
        times_tried++;
        if (!is_writable) return false;
        saved = days;
        return true;
    }

    bool save_switch(bool is_on) override
    {
        times_switch_tried++;
        if (!is_writable) return false;
        saved_switch = is_on;
        return true;
    }

    /* What a restart would find; 0 also for a day that is not there. */
    uint32_t saved_on(int64_t second) const
    {
        const DayOfSteps *const day = saved.find(StepDays::day_of(second));
        return day ? day->steps : 0;
    }
    uint32_t saved_today() const { return saved.today() ? saved.today()->steps : 0; }

    bool is_writable = true;
    int times_tried = 0, times_switch_tried = 0;
    KeptDays saved;
    std::optional<bool> saved_switch;
};

/* The clock of the watch, and the milliseconds since its start. */
struct FakeTimes {
    static uint32_t milliseconds() { return ms; }
    static std::optional<int64_t> time_of_day()
    {
        times_read++;
        return now;
    }

    static inline uint32_t ms = 0;
    static inline std::optional<int64_t> now;
    static inline int times_read = 0;
};

/* Sunday at noon, some time after the start. What is in `store` before start() is what the last run left. */
struct WalkingWatch {
    WalkingWatch()
    {
        FakeTimes::ms = 5000;
        FakeTimes::now = SUNDAY + 12 * AN_HOUR;
        FakeTimes::times_read = 0;
    }

    void start(bool is_on = true)
    {
        steps.start(is_on);
        steps.poll();
    }

    void set_clock(std::optional<int64_t> now) { FakeTimes::now = now; }
    void wait(int64_t seconds)
    {
        FakeTimes::ms += static_cast<uint32_t>(seconds * 1000);
        if (FakeTimes::now) *FakeTimes::now += seconds;
        steps.poll();
    }
    void wake()
    {
        steps.watch_was_asleep();
        steps.poll();
    }

    FakeStepPart part;
    FakeStepStore store;
    BackgroundSteps steps{ { true, part, store, FakeTimes::milliseconds, FakeTimes::time_of_day } };
};
