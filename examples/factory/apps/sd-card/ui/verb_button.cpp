#include "verb_button.h"

#include "ui_kit/cards.h"
#include "ui_kit/labels.h"
#include "ui_kit/made.h"
#include "value_rows.h"

#include <cstring>

namespace sd_card {

void VerbButton::build(lv_obj_t *card, const char *icon, const char *title, const TapHandler &on_tap)
{
    on_tap_ = on_tap;
    row_ = ui_made(ui_create_card_button(card, icon, title, "", nullptr));
    button_ = ui_row_control(row_);
    lv_obj_add_event_cb(button_, tap_cb, LV_EVENT_PRESSED, this);
    lv_obj_add_event_cb(button_, tap_cb, LV_EVENT_CLICKED, this);
    hide_row(row_);
}

void VerbButton::tap_cb(lv_event_t *event)
{
    VerbButton &self = *static_cast<VerbButton *>(lv_event_get_user_data(event));
    if (lv_event_get_code(event) == LV_EVENT_PRESSED) self.counts_ = true;
    else if (self.counts_) self.on_tap_.callback(self.on_tap_.user_data);
}

void VerbButton::change_to(const char *verb)
{
    verb_ = verb;
    counts_ = false;
    lv_obj_set_state(button_, LV_STATE_DISABLED, !verb);            /* no tap, no focus, */
    if (!verb) lv_obj_remove_state(button_, LV_STATE_PRESSED);      /* and it does not hear that the finger goes */
    lv_obj_set_style_opa(row_, verb ? LV_OPA_COVER : LV_OPA_TRANSP, LV_PART_MAIN);
}

bool VerbButton::says(const char *verb) const
{
    return verb_ && strcmp(verb_, verb) == 0;
}

void VerbButton::show(const char *verb)
{
    show_row(row_);
    if (says(verb)) return;
    ui_label_set_text_if_changed(lv_obj_get_child(button_, 0), verb);
    change_to(verb);
}

void VerbButton::show_nothing()
{
    show_row(row_);
    if (verb_) change_to(nullptr);
}

void VerbButton::hide()
{
    hide_row(row_);
    if (verb_) change_to(nullptr);
}

}   // namespace sd_card
