/**
 * @file  fake_haptic_parts.h
 * @brief A motor that remembers what it played, and a store that may refuse to write.
 */
#pragma once

#include "services/haptics/haptic_motor.h"
#include "services/haptics/haptic_store.h"

#include <mutex>
#include <vector>

typedef std::vector<int> Numbers;

class FakeMotor final : public HapticMotor {
public:
    void vibrate(uint8_t effect) override
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        played_.push_back(effect);
    }

    /* Since the last call. */
    Numbers played()
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        Numbers all;
        all.swap(played_);
        return all;
    }

private:
    std::mutex mutex_;
    Numbers played_;
};

class FakeStore final : public HapticStore {
public:
    bool save_tap_effect(uint8_t effect) override
    {
        effects.push_back(effect);
        return is_writable;
    }
    bool save_switch(bool is_on) override
    {
        switches.push_back(is_on);
        return is_writable;
    }

    bool is_writable = true;
    Numbers effects, switches;      /* every attempt to write */
};
