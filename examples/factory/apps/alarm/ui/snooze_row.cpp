#include "snooze_row.h"

#include "apps/alarm/domain/time_words.h"
#include "list_pill.h"
#include "ui_kit/fonts.h"
#include "ui_kit/labels.h"
#include "ui_kit/made.h"
#include "ui_kit/round_button.h"
#include "ui_kit/styles.h"
#include "ui_kit/theme.h"

namespace alarms {

static constexpr int32_t BUTTON_SIZE = 72;
static constexpr int32_t BESIDE_BUTTON = 12;        /* as much as above and below it */

void SnoozeRow::build(lv_obj_t *list, lv_event_cb_t cancel, void *user_data)
{
    pill_ = add_list_pill(list);
    lv_obj_remove_flag(pill_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(pill_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_pad_right(pill_, BESIDE_BUTTON, 0);
    lv_obj_t *const bell = ui_made(lv_label_create(pill_));
    lv_obj_add_style(bell, &ui_styles.accent_text, 0);
    lv_obj_set_style_text_font(bell, ui_symbol_font(), 0);
    lv_label_set_text(bell, LV_SYMBOL_BELL);
    build_words();
    lv_obj_t *const button = ui_made(ui_create_round_button(pill_, BUTTON_SIZE, RoundButton::Quiet, cancel, user_data));
    lv_obj_set_style_bg_color(button, UI_COLOR_CARD_FOCUS, 0);      /* a card's own colour would not show on a card */
    lv_obj_set_style_bg_color(button, UI_COLOR_DIVIDER, LV_STATE_PRESSED);
    ui_made(ui_add_button_text(button, LV_SYMBOL_CLOSE, ui_button_font()));
}

void SnoozeRow::build_words()
{
    lv_obj_t *const words = ui_made(lv_obj_create(pill_));
    lv_obj_remove_style_all(words);
    lv_obj_set_height(words, LV_SIZE_CONTENT);
    lv_obj_set_flex_grow(words, 1);
    lv_obj_set_flex_flow(words, LV_FLEX_FLOW_COLUMN);
    lv_obj_remove_flag(words, LV_OBJ_FLAG_CLICKABLE);
    which_ = ui_made(lv_label_create(words));
    lv_obj_set_style_text_font(which_, ui_body_font(), 0);
    lv_obj_set_style_text_color(which_, UI_COLOR_TEXT_PRIMARY, 0);
    when_ = add_small_label(words);
}

void SnoozeRow::show(const std::optional<Snooze> &snooze)
{
    show_if(pill_, snooze.has_value());
    if (!snooze) return;
    TimeText time;
    write_time(snooze->hour, snooze->minute, time);
    char which[24];
    lv_snprintf(which, sizeof(which), "%s snoozed", time);
    ui_label_set_text_if_changed(which_, which);
    RingsInText when;
    write_rings_again_in(snooze->left_ms / 1000 + (snooze->left_ms % 1000 != 0), when);
    ui_label_set_text_if_changed(when_, when);
}

}   // namespace alarms
