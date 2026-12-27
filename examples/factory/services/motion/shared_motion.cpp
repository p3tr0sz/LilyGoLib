#include "shared_motion.h"

void SharedMotion::add_user()
{
    users_++;
    if (!is_on_) switch_on();
}

void SharedMotion::remove_user()
{
    if (users_ == 0) return;
    users_--;
    if (users_ > 0 || !is_on_) return;
    is_on_ = false;
    part_.switch_off();
}

void SharedMotion::switch_on()
{
    since_last_try_.start(clock_());
    if (!part_.is_ready()) return;
    old_angle_count_ = part_.last_reading().angle_count;
    is_on_ = part_.switch_on();
}

MotionSnapshot SharedMotion::read()
{
    if (users_ > 0 && !is_on_ && since_last_try_.elapsed(clock_()) >= TRY_AGAIN_MS) switch_on();
    if (!is_on_) return {};

    const MotionReading reading = part_.last_reading();
    MotionSnapshot snapshot;
    snapshot.acceleration = reading.acceleration;
    if (reading.angle_count == old_angle_count_) return snapshot;
    snapshot.is_valid = true;
    snapshot.roll = reading.roll;
    snapshot.pitch = reading.pitch;
    snapshot.heading = reading.heading;
    snapshot.age_ms = clock_() - reading.measured_ms;
    return snapshot;
}
