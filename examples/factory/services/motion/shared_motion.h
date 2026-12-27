/**
 * @file  shared_motion.h
 * @brief Counts who uses the sensor, and switches it on for the first and off after the last (motion.h).
 */
#pragma once

#include "core/time/clock.h"
#include "core/time/elapsed_time.h"
#include "motion_part.h"

class SharedMotion final : public MotionSensor {
public:
    static constexpr uint32_t TRY_AGAIN_MS = 1000;

    SharedMotion(MotionPart &part, Clock clock) : part_(part), clock_(clock) {}
    SharedMotion(const SharedMotion &) = delete;
    SharedMotion &operator=(const SharedMotion &) = delete;

    MotionSnapshot read() override;
    bool is_on() const override { return is_on_; }
    void add_user() override;
    void remove_user() override;

private:
    void switch_on();

    MotionPart &part_;
    const Clock clock_;
    uint32_t users_ = 0;
    bool is_on_ = false;
    ElapsedTime since_last_try_;
    uint32_t old_angle_count_ = 0;      /* measured before it was switched on */
};
