/**
 * @file      RepSetTracker.h
 * @brief     Turns the stream of repetition counts reported by the BHI260AP Klio
 *            algorithm into sets: the set in progress and the sets already finished.
 * @license   MIT
 *
 * The tracker has no hardware dependency, so it also builds on the host
 * (see tools/rep_set_tracker_host_test.cpp).
 *
 * It does not assume how the sensor behaves between sets. A sensor that keeps
 * counting up across sets and a sensor that starts again from zero give the
 * same result, because every set is measured from the count at which the
 * previous one ended.
 */
#pragma once

#include <math.h>
#include <stdint.h>

class RepSetTracker
{
public:
    // A set shorter than this is noise and is dropped instead of being recorded.
    static constexpr float MIN_SET_REPS = 1.0f;
    // The sensor count falling back by more than this means it restarted from zero.
    static constexpr float SENSOR_RESTART_DROP = 0.5f;

    explicit RepSetTracker(uint32_t idle_timeout_ms) : _idle_timeout_ms(idle_timeout_ms) {}

    // Feed every repetition count the sensor reports.
    void onSensorCount(float sensor_count, uint32_t now_ms)
    {
        if (sensor_count < _sensor_peak - SENSOR_RESTART_DROP) {
            closeSet();
            _sensor_peak = 0;
            _set_start = 0;
        }
        if (sensor_count > _sensor_peak) {
            _sensor_peak = sensor_count;
            _last_progress_ms = now_ms;
        }
    }

    // Call regularly: closes the set once no repetition was added for the idle timeout.
    void onTick(uint32_t now_ms)
    {
        if (count() >= MIN_SET_REPS && now_ms - _last_progress_ms >= _idle_timeout_ms) {
            closeSet();
        }
    }

    // Forget the set in progress without recording it.
    void discardCurrentSet()
    {
        _set_start = _sensor_peak;
    }

    // Repetitions in the set in progress, fractional as the sensor reports them.
    float count() const
    {
        return _sensor_peak - _set_start;
    }

    uint16_t finishedSets() const
    {
        return _finished_sets;
    }

    // Repetitions in the most recently finished set.
    float lastSetCount() const
    {
        return _last_set_count;
    }

    static int wholeReps(float count)
    {
        return (int)lroundf(count);
    }

private:
    void closeSet()
    {
        if (count() >= MIN_SET_REPS) {
            _last_set_count = count();
            _finished_sets++;
        }
        _set_start = _sensor_peak;
    }

    uint32_t _idle_timeout_ms;
    uint32_t _last_progress_ms = 0;
    float _sensor_peak = 0;
    float _set_start = 0;
    float _last_set_count = 0;
    uint16_t _finished_sets = 0;
};
