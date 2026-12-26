#include "feedback_wiring.h"

#include "services/haptics/haptics.h"
#include "ui_kit/feedback.h"

static constexpr bool is_same(Feedback kind, Haptic haptic) { return static_cast<int>(kind) == static_cast<int>(haptic); }

static_assert(is_same(Feedback::Tap, Haptic::Tap) && is_same(Feedback::Success, Haptic::Success)
              && is_same(Feedback::Failure, Haptic::Failure) && is_same(Feedback::Start, Haptic::Start)
              && is_same(Feedback::Stop, Haptic::Stop) && is_same(Feedback::Alert, Haptic::Alert),
              "the kind is passed on as its number");

void ui_feedback_connect(void)
{
    ui_set_feedback([](Feedback kind) { haptics().play(static_cast<Haptic>(kind)); });
}
