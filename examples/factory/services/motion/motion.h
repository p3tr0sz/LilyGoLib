/**
 * @file  motion.h
 * @brief How the watch is held and moved. The sensor measures while at least one MotionSubscription exists.
 *
 * UI thread only, all of it. The sensor's own callbacks run there too: only the loop task asks the chip for data, and
 * that is the UI thread. After the start of the watch a task of its own prepares the sensor. It does nothing here but
 * make it available, so whoever subscribes before is counted and gets values as soon as it is ready.
 */
#pragma once

#include <cstdint>
#include <optional>

struct Acceleration {
    float x, y, z;                  /* m/s², with gravity */
};

struct MotionSnapshot {
    bool is_valid = false;          /* false: no angles since the sensor was switched on, those below mean nothing */
    float roll = 0, pitch = 0, heading = 0;     /* degrees. No compass: heading starts anywhere and drifts */
    uint32_t age_ms = 0;            /* of the angles */
    std::optional<Acceleration> acceleration;   /* also from a sensor that has no angles */
};

class MotionSensor {
public:
    /* The newest values, from the memory: it waits for nothing. */
    virtual MotionSnapshot read() = 0;

    /* false although somebody uses it: there is no sensor, it is not ready yet or it refused. read() tries again, at most
     * once a second. */
    virtual bool is_on() const = 0;

    /* Only for MotionSubscription, and for hw_register_imu_process() and hw_unregister_imu_process() until their callers
     * have subscriptions. Each user is counted, also when the sensor cannot be switched on. */
    virtual void add_user() = 0;
    virtual void remove_user() = 0;

protected:
    ~MotionSensor() = default;
};

class MotionSubscription {
public:
    explicit MotionSubscription(MotionSensor &sensor) : sensor_(sensor) { sensor_.add_user(); }
    ~MotionSubscription() { sensor_.remove_user(); }
    MotionSubscription(const MotionSubscription &) = delete;
    MotionSubscription &operator=(const MotionSubscription &) = delete;

    MotionSnapshot read() const { return sensor_.read(); }
    bool is_on() const { return sensor_.is_on(); }

private:
    MotionSensor &sensor_;
};

MotionSensor &motion_service();
