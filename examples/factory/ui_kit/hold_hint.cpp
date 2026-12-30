#include "hold_hint.h"

#include "feedback.h"
#include "hold_to_confirm.h"
#include "page.h"
#include "toast.h"

static void hold_is_felt() { ui_feedback(Feedback::Success); }

void ui_act_on_hold(lv_obj_t *control, const char *hint)
{
    static const HoldSurroundings surroundings = { hold_is_felt, ui_toast, ui_swipe_back_is_moving };
    hold_to_confirm(control, hint, surroundings);
}

void ui_act_on_hold_as_the_page_says(lv_obj_t *control)
{
    static const HoldSurroundings surroundings = { hold_is_felt, [](const char *) {}, ui_swipe_back_is_moving };
    hold_to_confirm(control, "", surroundings);
}
