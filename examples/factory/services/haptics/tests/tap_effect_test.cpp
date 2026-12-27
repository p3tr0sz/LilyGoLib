#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  tap_effect_test.cpp
 * @brief Host tests for the effect of a tap: trying one, choosing one, and what is written then.
 */
#include "tools/host_test.h"

#include "fake_haptic_parts.h"
#include "services/haptics/shared_haptics.h"

namespace {

struct Watch {
    Watch() { haptics.start({ 5, true }); }

    FakeMotor motor;
    FakeStore store;
    SharedHaptics haptics{ motor, store };
};

}   // namespace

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
#endif
