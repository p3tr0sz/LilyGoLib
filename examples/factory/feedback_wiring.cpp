#include "feedback_wiring.h"

#include "hal_interface.h"
#include "ui_kit/feedback.h"

static hw_haptic_t haptic_of(Feedback kind)
{
    switch (kind) {
    case Feedback::Tap:     return HW_HAPTIC_TAP;
    case Feedback::Success: return HW_HAPTIC_SUCCESS;
    case Feedback::Failure: return HW_HAPTIC_FAILURE;
    case Feedback::Start:   return HW_HAPTIC_START;
    case Feedback::Stop:    return HW_HAPTIC_STOP;
    case Feedback::Alert:   return HW_HAPTIC_ALERT;
    }
    return HW_HAPTIC_TAP;
}

void ui_feedback_connect(void)
{
    ui_set_feedback([](Feedback kind) { hw_haptic(haptic_of(kind)); });
}
