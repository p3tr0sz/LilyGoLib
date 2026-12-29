/**
 * @file  background_steps.h
 * @brief When the sensor counts, when its queue is read and when the count is written (steps.h). What the sensor fails at is
 *        in the log once, until it works again: a line for each time would push out all others.
 */
#pragma once

#include "chip_total.h"
#include "core/time/clock.h"
#include "core/time/elapsed_time.h"
#include "step_part.h"
#include "step_store.h"
#include "steps.h"

struct StepParts {
    bool can_count;
    StepPart &part;
    StepStore &store;
    Clock clock;
    std::optional<int64_t> (*time_of_day)();        /* time_of_day_now() of services/clock/ */
};

class BackgroundSteps final : public StepCounter, private StepListener {
public:
    static constexpr uint32_t SAVE_AFTER_STEPS = 10;
    static constexpr uint32_t SAVE_EVERY_MS = 30 * 1000;        /* the flash and the card wear, and are slow */
    static constexpr uint32_t TRY_AGAIN_MS = 60 * 1000;
    static constexpr uint32_t READ_AGAIN_MS = 2 * 1000;         /* the bus may be disturbed for a moment */
    static constexpr int QUICK_READS = 5;                       /* then every TRY_AGAIN_MS */

    explicit BackgroundSteps(const StepParts &parts) : parts_(parts) {}
    BackgroundSteps(const BackgroundSteps &) = delete;
    BackgroundSteps &operator=(const BackgroundSteps &) = delete;

    void start(bool is_on);

    bool is_on() const override { return is_on_; }
    bool switch_on() override;
    bool switch_off() override;
    std::optional<uint32_t> today() override;
    std::optional<LastDays> last_days() override;
    void poll() override;
    void watch_was_asleep() override;
    bool save_now() override;

private:
    void steps_reported(const StepReport &report) override;
    void log_first_report(uint32_t total);
    void read_queue();
    void read_queue_if_due();
    void count_if_possible();
    bool save_switch();
    bool is_worth_saving() const;
    void save_from_time_to_time();
    bool write();

    const StepParts parts_;
    StepDays days_;
    ChipTotal chip_total_;
    KeptDays saved_;
    std::optional<ElapsedTime> since_last_save_;
    std::optional<ElapsedTime> since_refusal_;
    std::optional<ElapsedTime> since_failed_read_;
    std::optional<ElapsedTime> until_first_report_;     /* nothing: it came */
    std::optional<bool> saved_switch_;      /* nothing: not known, as the last writing failed */
    bool is_on_ = false;
    bool is_counting_ = false;
    bool queue_waits_ = false;              /* that of the last sleep */
    int failed_reads_ = 0;                  /* in a row, also over several sleeps; not counted beyond QUICK_READS */
    bool is_reading_queue_ = false;
    bool is_refusal_in_log_ = false;
};
