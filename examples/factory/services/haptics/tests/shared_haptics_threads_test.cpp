#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  shared_haptics_threads_test.cpp
 * @brief Other tasks play and mute while the UI thread chooses and switches; also under the thread sanitizer.
 */
#include "tools/host_test.h"

#include "fake_haptic_parts.h"
#include "services/haptics/shared_haptics.h"

#include <algorithm>
#include <thread>

TEST(haptics_played_by_other_tasks_never_change_the_effect_that_is_being_chosen)
{
    constexpr int ROUNDS = 2000;
    FakeMotor motor;
    FakeStore store;
    SharedHaptics haptics(motor, store);
    haptics.start({ 30, true });

    const auto play_all = [&haptics](Haptic kind) {
        for (int i = 0; i < ROUNDS; i++) {
            haptics.play(kind);
            haptics.play(Haptic::Tap);
        }
    };
    std::thread one(play_all, Haptic::Success), other(play_all, Haptic::Alert);
    int wrong = 0;
    for (int i = 0; i < ROUNDS; i++) {
        const uint8_t effect = 30 + i % 2;
        haptics.choose_tap_effect(effect);
        if (haptics.tap_effect() != effect) wrong++;
    }
    one.join();
    other.join();

    EXPECT_EQ(wrong, 0);
    EXPECT_EQ(haptics.tap_effect(), 31);
    EXPECT_EQ(store.effects.back(), 31);
    const Numbers played = motor.played();
    EXPECT_EQ(played.size(), size_t(4 * ROUNDS));
    EXPECT_EQ(std::count(played.begin(), played.end(), 10), ROUNDS);
    EXPECT_EQ(std::count(played.begin(), played.end(), 15), ROUNDS);
    EXPECT_EQ(std::count_if(played.begin(), played.end(), [](int effect) { return effect == 30 || effect == 31; }),
              2 * ROUNDS);
}

TEST(haptics_can_be_muted_and_switched_while_other_tasks_play)
{
    constexpr int ROUNDS = 2000;
    FakeMotor motor;
    FakeStore store;
    SharedHaptics haptics(motor, store);
    haptics.start({ 30, true });
    std::thread player([&haptics] {
        for (int i = 0; i < ROUNDS; i++) {
            haptics.play(Haptic::Success);
            haptics.play_tap_effect_although_off();
        }
    });
    std::thread display([&haptics] {
        for (int i = 0; i < ROUNDS; i++) {
            haptics.mute();
            haptics.unmute();
        }
    });
    for (int i = 0; i < ROUNDS; i++) {
        haptics.switch_off();
        haptics.switch_on();
    }
    player.join();
    display.join();
    const Numbers played = motor.played();
    EXPECT_TRUE(std::all_of(played.begin(), played.end(), [](int effect) { return effect == 10 || effect == 30; }));
    EXPECT_TRUE(haptics.is_on());
    haptics.play(Haptic::Tap);
    EXPECT_EQ(motor.played(), Numbers{ 30 });
}
#endif
