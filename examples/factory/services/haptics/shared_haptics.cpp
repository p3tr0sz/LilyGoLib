#include "shared_haptics.h"

void SharedHaptics::start(const SavedHaptics &saved)
{
    tap_effect_ = valid_tap_effect(saved.tap_effect);
    is_on_ = saved.is_on;
    is_started_ = is_effect_saved_ = is_switch_saved_ = true;
}

/* Each a different feel. */
uint8_t SharedHaptics::effect_of(Haptic kind) const
{
    switch (kind) {
    case Haptic::Success: return 10;    /* double click, 100 % */
    case Haptic::Failure: return 12;    /* triple click, 100 % */
    case Haptic::Start:   return 17;    /* strong click 1, 100 % */
    case Haptic::Stop:    return 27;    /* short double click, strong 1 */
    case Haptic::Alert:   return 15;    /* 750 ms alert, 100 % */
    case Haptic::Tap:     break;
    }
    return tap_effect_;
}

void SharedHaptics::play(Haptic kind)
{
    if (is_muted_) return;
    if (!is_on_ && kind != Haptic::Alert) return;
    motor_.vibrate(effect_of(kind));
}

void SharedHaptics::play_tap_effect_although_off()
{
    if (!is_muted_) motor_.vibrate(tap_effect_);
}

bool SharedHaptics::choose_tap_effect(uint8_t effect)
{
    effect = valid_tap_effect(effect);
    if (effect == tap_effect_ && is_effect_saved_) return true;
    tap_effect_ = effect;
    is_effect_saved_ = is_started_ && store_.save_tap_effect(effect);
    return is_effect_saved_;
}

bool SharedHaptics::switch_to(bool is_on)
{
    if (is_on == is_on_ && is_switch_saved_) return true;
    is_on_ = is_on;
    is_switch_saved_ = is_started_ && store_.save_switch(is_on);
    return is_switch_saved_;
}
