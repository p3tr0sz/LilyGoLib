/**
 * @file  haptics.h
 * @brief What the watch says by vibrating: one vibration for each meaning, and the effect a person chose for taps.
 *
 * Any task may play, mute and ask. Playing waits for the board lock, which the UI thread has for each round of its loop:
 * so not from an interrupt or a timer callback, and not while holding a lock that the UI thread may want.
 * Choosing the effect and the switch write settings.json: UI thread only, as trying one.
 */
#pragma once

#include <cstdint>

enum class Haptic : uint8_t {
    Tap,        /* a control changed; the effect chosen in Vibration. Use it sparingly */
    Success,    /* something asked for worked */
    Failure,
    Start,      /* a stopwatch or timer runs */
    Stop,       /* it stopped, paused or was cancelled */
    Alert,      /* needs attention now: an alarm or a timer rings. Also plays with vibration switched off */
};

/* Effects of the DRV2605's library 1. A board with a plain motor has only one, and ignores the number. */
constexpr uint8_t FIRST_TAP_EFFECT = 1;
constexpr uint8_t LAST_TAP_EFFECT = 117;
constexpr uint8_t DEFAULT_TAP_EFFECT = FIRST_TAP_EFFECT;

/* The default for anything out of range. Takes any number a settings file can hold. */
constexpr uint8_t valid_tap_effect(double effect)
{
    return effect >= FIRST_TAP_EFFECT && effect <= LAST_TAP_EFFECT ? static_cast<uint8_t>(effect) : DEFAULT_TAP_EFFECT;
}

class Haptics {
public:
    /* Nothing while muted, without a motor, or with vibration switched off, except Alert. */
    virtual void play(Haptic kind) = 0;

    /* For "Play" in Vibration: the chosen effect, also with vibration switched off. Not while muted. */
    virtual void play_tap_effect_although_off() = 0;

    virtual uint8_t tap_effect() const = 0;

    /* The effect is used at once, the default for one out of range. false: it could not be saved, so it is lost with the
     * next restart; choosing it again tries again. An effect that is saved already is not written a second time. */
    virtual bool choose_tap_effect(uint8_t effect) = 0;

    /* The effect is used at once, but not saved: for each step while the person still moves through them. Choosing the
     * last one saves it. */
    virtual void try_tap_effect(uint8_t effect) = 0;

    /* Settings > Vibration, which only the watch UI has: other boards are always on. Results as above. */
    virtual bool is_on() const = 0;
    virtual bool switch_on() = 0;
    virtual bool switch_off() = 0;

    /* While the display is off. Nothing plays then, not even Alert: who rings wakes the display first. */
    virtual void mute() = 0;
    virtual void unmute() = 0;

protected:
    ~Haptics() = default;
};

Haptics &haptics();

/* As they were in settings.json. */
struct SavedHaptics {
    uint8_t tap_effect;
    bool is_on;
};

/* Only for hw_init(), when it has read the settings. Until then taps have the default effect, vibration is on, and
 * nothing is written. */
void start_haptics(const SavedHaptics &saved);
