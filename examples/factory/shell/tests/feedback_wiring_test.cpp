/**
 * @file  feedback_wiring_test.cpp
 * @brief What the shared widgets want felt reaches the haptics service, each kind as the one of the same name.
 */
#ifdef LIFECYCLE_HOST_TEST

#include <vector>

#include "services/haptics/haptics.h"
#include "shell/feedback_wiring.h"
#include "tools/host_test.h"
#include "ui_kit/feedback.h"

namespace {

class HapticsThatNote final : public Haptics {
public:
    void play(Haptic kind) override { played.push_back(kind); }
    void play_tap_effect_although_off() override {}
    uint8_t tap_effect() const override { return DEFAULT_TAP_EFFECT; }
    void try_tap_effect(uint8_t) override {}
    bool choose_tap_effect(uint8_t) override { return true; }
    bool is_on() const override { return true; }
    bool switch_on() override { return true; }
    bool switch_off() override { return true; }
    void mute() override {}
    void unmute() override {}

    std::vector<Haptic> played;
};

HapticsThatNote noted;

}  // namespace

/* In place of the one of the board (services/haptics/hal/), which this program is built without. */
Haptics &haptics()
{
    return noted;
}

TEST(each_feedback_of_the_widgets_plays_the_haptic_of_the_same_name)
{
    noted.played.clear();
    ui_feedback_connect();
    for (Feedback kind : { Feedback::Tap, Feedback::Success, Feedback::Failure, Feedback::Start, Feedback::Stop,
                           Feedback::Alert }) {
        ui_feedback(kind);
    }
    ui_set_feedback(nullptr);
    const std::vector<Haptic> expected = { Haptic::Tap, Haptic::Success, Haptic::Failure, Haptic::Start, Haptic::Stop,
                                           Haptic::Alert };
    EXPECT_TRUE(noted.played == expected);
}

#endif /* LIFECYCLE_HOST_TEST */
