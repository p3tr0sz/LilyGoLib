#include "hold_hint.h"

#include "feedback.h"
#include "hold_to_confirm.h"
#include "page.h"
#include "toast.h"

void ui_act_on_hold(lv_obj_t *control, const char *hint)
{
    static const HoldSurroundings surroundings = {
        [] { ui_feedback(Feedback::Success); },
        ui_toast,
        ui_swipe_back_is_moving,
    };
    hold_to_confirm(control, hint, surroundings);
}
