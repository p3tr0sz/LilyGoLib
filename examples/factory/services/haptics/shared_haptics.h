/**
 * @file  shared_haptics.h
 * @brief What plays when, and what is written when (haptics.h).
 *
 * The effect travels with each vibration, and the motor remembers none: so nothing that plays can change the chosen
 * one, and no lock is needed here.
 */
#pragma once

#include "haptic_motor.h"
#include "haptic_store.h"
#include "haptics.h"

#include <atomic>

class SharedHaptics final : public Haptics {
public:
    SharedHaptics(HapticMotor &motor, HapticStore &store) : motor_(motor), store_(store) {}
    SharedHaptics(const SharedHaptics &) = delete;
    SharedHaptics &operator=(const SharedHaptics &) = delete;

    void start(const SavedHaptics &saved);

    void play(Haptic kind) override;
    void play_tap_effect_although_off() override;
    uint8_t tap_effect() const override { return tap_effect_; }
    bool choose_tap_effect(uint8_t effect) override;
    void try_tap_effect(uint8_t effect) override { tap_effect_ = valid_tap_effect(effect); }
    bool is_on() const override { return is_on_; }
    bool switch_on() override { return switch_to(true); }
    bool switch_off() override { return switch_to(false); }
    void mute() override { is_muted_ = true; }
    void unmute() override { is_muted_ = false; }

private:
    uint8_t effect_of(Haptic kind) const;
    bool switch_to(bool is_on);

    HapticMotor &motor_;
    HapticStore &store_;
    std::atomic<uint8_t> tap_effect_{ DEFAULT_TAP_EFFECT };
    std::atomic<bool> is_on_{ true };
    std::atomic<bool> is_muted_{ false };

    /* UI thread. */
    bool is_started_ = false;           /* before that a write would replace the settings that were not read yet */
    uint8_t saved_effect_ = 0;          /* 0: not known, as the last write failed */
    bool is_switch_saved_ = false;
};
