/**
 * @file  hold_hint.h
 * @brief A control that acts only when it is held, and says so when it is tapped. For what cannot be undone.
 */
#pragma once

#include <lvgl.h>

/* The LV_EVENT_CLICKED handlers of `control` run after about a second of holding, with a finger, a key or the button of an
 * encoder, and the person feels it. A tap shows `hint` as a toast. `hint` has to live as long as the control: best say
 * what the hold does, "Hold to delete". Without memory the control does nothing (hold_to_confirm.h). */
void ui_act_on_hold(lv_obj_t *control, const char *hint = "Hold to confirm");

/* The same on a page that says all the time that its controls have to be held: a tap shows no toast, which would only lie
 * over them. */
void ui_act_on_hold_as_the_page_says(lv_obj_t *control);
