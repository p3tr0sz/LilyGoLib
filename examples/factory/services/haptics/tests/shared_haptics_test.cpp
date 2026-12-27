#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  shared_haptics_test.cpp
 * @brief Host tests for what vibrates when, and what is written when.
 */
#include "tools/host_test.h"

#include "fake_haptic_parts.h"
#include "services/haptics/no_motor.h"
#include "services/haptics/shared_haptics.h"

#include <cmath>

namespace {

const Haptic ALL_KINDS[] = { Haptic::Tap, Haptic::Success, Haptic::Failure, Haptic::Start, Haptic::Stop, Haptic::Alert };

struct Watch {
    explicit Watch(const SavedHaptics &saved = { 5, true }) { haptics.start(saved); }

    Numbers played_of_all_kinds()
    {
        for (Haptic kind : ALL_KINDS) haptics.play(kind);
        return motor.played();
    }

    FakeMotor motor;
    FakeStore store;
    SharedHaptics haptics{ motor, store };
};

}   // namespace

TEST(haptics_play_an_effect_for_each_meaning_and_the_chosen_one_for_a_tap)
{
    Watch watch;
    EXPECT_EQ(watch.played_of_all_kinds(), (Numbers{ 5, 10, 12, 17, 27, 15 }));
    EXPECT_EQ(watch.haptics.tap_effect(), 5);
    EXPECT_TRUE(watch.store.effects.empty());
    watch.haptics.play(Haptic::Tap);
    EXPECT_EQ(watch.motor.played(), Numbers{ 5 });
}

TEST(haptics_play_an_unknown_kind_as_a_tap)
{
    Watch watch;
    watch.haptics.play(static_cast<Haptic>(200));
    EXPECT_EQ(watch.motor.played(), Numbers{ 5 });
}

TEST(haptics_take_effects_1_to_117_and_1_for_all_others)
{
    const struct { uint8_t chosen, used; } CASES[] = { { 0, 1 }, { 1, 1 }, { 2, 2 }, { 117, 117 }, { 118, 1 }, { 255, 1 } };
    for (const auto &one : CASES) {
        Watch chosen, saved({ one.chosen, true });
        EXPECT_TRUE(chosen.haptics.choose_tap_effect(one.chosen));
        EXPECT_EQ(chosen.haptics.tap_effect(), one.used);
        EXPECT_EQ(chosen.store.effects, Numbers{ one.used });
        EXPECT_EQ(saved.haptics.tap_effect(), one.used);
        saved.haptics.play(Haptic::Tap);
        EXPECT_EQ(saved.motor.played(), Numbers{ one.used });
    }
}

TEST(haptics_read_any_number_of_a_settings_file)
{
    for (double number : { -1.0, 0.0, 0.5, 117.5, 257.0, 300.0, 1e300, -1e300, double(INFINITY), double(NAN) }) {
        EXPECT_EQ(valid_tap_effect(number), DEFAULT_TAP_EFFECT);
    }
    EXPECT_EQ(valid_tap_effect(42.0), 42);
    EXPECT_EQ(valid_tap_effect(117.0), 117);
}

TEST(haptics_write_an_effect_once)
{
    Watch watch;
    EXPECT_TRUE(watch.haptics.choose_tap_effect(5));
    EXPECT_TRUE(watch.store.effects.empty());
    EXPECT_TRUE(watch.haptics.choose_tap_effect(6));
    EXPECT_TRUE(watch.haptics.choose_tap_effect(6));
    EXPECT_EQ(watch.store.effects, Numbers{ 6 });
}

TEST(haptics_use_an_effect_that_is_tried_and_write_it_only_when_it_is_chosen)
{
    Watch watch;
    for (uint8_t effect : { 6, 7, 8 }) {
        watch.haptics.try_tap_effect(effect);
        EXPECT_EQ(watch.haptics.tap_effect(), effect);
        watch.haptics.play(Haptic::Tap);
    }
    EXPECT_EQ(watch.motor.played(), (Numbers{ 6, 7, 8 }));
    EXPECT_TRUE(watch.store.effects.empty());
    EXPECT_TRUE(watch.haptics.choose_tap_effect(8));
    EXPECT_TRUE(watch.haptics.choose_tap_effect(8));
    EXPECT_EQ(watch.store.effects, Numbers{ 8 });
}

TEST(haptics_write_nothing_when_the_person_goes_back_to_the_saved_effect)
{
    Watch watch;
    watch.haptics.try_tap_effect(90);
    watch.haptics.try_tap_effect(5);
    EXPECT_TRUE(watch.haptics.choose_tap_effect(5));
    EXPECT_TRUE(watch.store.effects.empty());
}

/* The refused one may be written along with another setting later, so the old one has to be written over it. */
TEST(haptics_write_the_saved_effect_again_after_another_was_refused)
{
    Watch watch;
    watch.store.is_writable = false;
    EXPECT_FALSE(watch.haptics.choose_tap_effect(7));
    watch.store.is_writable = true;
    watch.haptics.try_tap_effect(5);
    EXPECT_TRUE(watch.haptics.choose_tap_effect(5));
    EXPECT_EQ(watch.store.effects, (Numbers{ 7, 5 }));
}

TEST(haptics_try_the_default_for_an_effect_out_of_range)
{
    Watch watch;
    for (uint8_t effect : { 0, 118, 255 }) {
        watch.haptics.try_tap_effect(20);
        watch.haptics.try_tap_effect(effect);
        EXPECT_EQ(watch.haptics.tap_effect(), DEFAULT_TAP_EFFECT);
    }
}

TEST(haptics_tried_before_the_settings_are_read_give_way_to_them)
{
    FakeMotor motor;
    FakeStore store;
    SharedHaptics haptics(motor, store);
    haptics.try_tap_effect(9);
    EXPECT_EQ(haptics.tap_effect(), 9);
    haptics.start({ 20, true });
    EXPECT_EQ(haptics.tap_effect(), 20);
    EXPECT_TRUE(haptics.choose_tap_effect(20));
    EXPECT_TRUE(store.effects.empty());
}

TEST(haptics_use_an_effect_that_was_not_written_and_try_again_when_it_is_chosen_again)
{
    Watch watch;
    watch.store.is_writable = false;
    EXPECT_FALSE(watch.haptics.choose_tap_effect(7));
    EXPECT_FALSE(watch.haptics.choose_tap_effect(7));
    EXPECT_EQ(watch.haptics.tap_effect(), 7);
    watch.haptics.play(Haptic::Tap);
    EXPECT_EQ(watch.motor.played(), Numbers{ 7 });
    watch.store.is_writable = true;
    EXPECT_TRUE(watch.haptics.choose_tap_effect(7));
    EXPECT_TRUE(watch.haptics.choose_tap_effect(7));
    EXPECT_EQ(watch.store.effects, (Numbers{ 7, 7, 7 }));
}

TEST(haptics_switched_off_play_only_alerts_and_what_the_vibration_app_asks_for)
{
    Watch watch({ 5, false });
    EXPECT_FALSE(watch.haptics.is_on());
    EXPECT_EQ(watch.played_of_all_kinds(), Numbers{ 15 });
    watch.haptics.play_tap_effect_although_off();
    EXPECT_EQ(watch.motor.played(), Numbers{ 5 });
    EXPECT_FALSE(watch.haptics.is_on());
}

TEST(haptics_write_the_switch_once_and_use_it_also_when_it_was_not_written)
{
    Watch watch;
    EXPECT_TRUE(watch.haptics.switch_on());
    EXPECT_TRUE(watch.store.switches.empty());
    EXPECT_TRUE(watch.haptics.switch_off());
    EXPECT_TRUE(watch.haptics.switch_off());
    EXPECT_EQ(watch.store.switches, Numbers{ 0 });
    watch.store.is_writable = false;
    EXPECT_FALSE(watch.haptics.switch_on());
    EXPECT_TRUE(watch.haptics.is_on());
    EXPECT_FALSE(watch.haptics.switch_on());
    EXPECT_EQ(watch.store.switches, (Numbers{ 0, 1, 1 }));
    EXPECT_TRUE(watch.store.effects.empty());
}

TEST(haptics_play_nothing_while_muted_whether_switched_on_or_off)
{
    for (bool is_on : { true, false }) {
        Watch watch({ 5, is_on });
        watch.haptics.mute();
        watch.haptics.mute();
        watch.haptics.play_tap_effect_although_off();
        EXPECT_TRUE(watch.played_of_all_kinds().empty());
        EXPECT_TRUE(watch.haptics.choose_tap_effect(9));
        watch.haptics.unmute();
        watch.haptics.play_tap_effect_although_off();
        EXPECT_EQ(watch.motor.played(), Numbers{ 9 });
        EXPECT_EQ(watch.haptics.is_on(), is_on);
    }
}

TEST(haptics_before_the_settings_are_read_play_the_default_and_write_nothing)
{
    FakeMotor motor;
    FakeStore store;
    SharedHaptics haptics(motor, store);
    haptics.play(Haptic::Tap);
    EXPECT_EQ(motor.played(), Numbers{ 1 });
    EXPECT_TRUE(haptics.is_on());
    EXPECT_FALSE(haptics.choose_tap_effect(1));
    EXPECT_FALSE(haptics.choose_tap_effect(9));
    EXPECT_FALSE(haptics.switch_off());
    EXPECT_EQ(haptics.tap_effect(), 9);
    haptics.start({ 20, true });
    EXPECT_EQ(haptics.tap_effect(), 20);
    EXPECT_TRUE(haptics.is_on());
    EXPECT_TRUE(store.effects.empty() && store.switches.empty());
    EXPECT_TRUE(haptics.choose_tap_effect(9));
    EXPECT_EQ(store.effects, Numbers{ 9 });
}

TEST(haptics_stay_muted_when_the_settings_are_read)
{
    FakeMotor motor;
    FakeStore store;
    SharedHaptics haptics(motor, store);
    haptics.mute();
    haptics.start({ 5, true });
    haptics.play(Haptic::Alert);
    EXPECT_TRUE(motor.played().empty());
}

TEST(haptics_without_a_motor_still_keep_the_choices)
{
    NoMotor motor;
    FakeStore store;
    SharedHaptics haptics(motor, store);
    haptics.start({ 5, true });
    haptics.play(Haptic::Alert);
    haptics.play_tap_effect_although_off();
    EXPECT_TRUE(haptics.choose_tap_effect(6));
    EXPECT_EQ(haptics.tap_effect(), 6);
    EXPECT_EQ(store.effects, Numbers{ 6 });
}
#endif
