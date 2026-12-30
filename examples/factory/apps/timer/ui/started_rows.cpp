#include "started_rows.h"

#include "apps/timer/domain/length_text.h"
#include "column.h"
#include "ui_kit/fonts.h"
#include "ui_kit/labels.h"
#include "ui_kit/made.h"
#include "ui_kit/pill_row.h"
#include "ui_kit/round_button.h"
#include "ui_kit/theme.h"

namespace timer {

static constexpr int32_t BUTTON_SIZE = 82, AROUND_BUTTON = 8;
static constexpr int32_t BEFORE_TIME = 28;              /* clear of the round end of the row */

static void set_slot(lv_obj_t *widget, size_t slot) { lv_obj_set_user_data(widget, reinterpret_cast<void *>(slot)); }

size_t StartedRows::slot_of(lv_event_t *event)
{
    return reinterpret_cast<size_t>(lv_obj_get_user_data(lv_event_get_current_target_obj(event)));
}

void StartedRows::build(lv_obj_t *parent, lv_event_cb_t open, lv_event_cb_t pause_or_resume, void *user_data)
{
    column_ = add_column(parent);
    lv_obj_set_style_pad_row(column_, 8, 0);
    lv_obj_set_style_pad_ver(column_, 8, 0);
    for (size_t slot = 0; slot < rows_.size(); slot++) {
        Row &row = rows_[slot];
        row.row = ui_made(ui_create_pill_row(column_));
        lv_obj_set_style_radius(row.row, BUTTON_SIZE / 2 + AROUND_BUTTON, 0);
        lv_obj_set_style_pad_all(row.row, AROUND_BUTTON, 0);
        lv_obj_set_style_pad_left(row.row, BEFORE_TIME, 0);
        lv_obj_add_event_cb(row.row, open, LV_EVENT_CLICKED, user_data);
        add_texts(row);
        lv_obj_t *const button = ui_made(ui_create_round_button(row.row, BUTTON_SIZE, RoundButton::Main, pause_or_resume, user_data));
        row.symbol = ui_made(ui_add_button_text(button, LV_SYMBOL_PAUSE, ui_symbol_font()));
        set_slot(row.row, slot);
        set_slot(button, slot);
        lv_obj_add_flag(row.row, LV_OBJ_FLAG_HIDDEN);
    }
}

void StartedRows::add_texts(Row &row)
{
    lv_obj_t *const texts = add_column(row.row);
    lv_obj_set_flex_align(texts, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_flex_grow(texts, 1);
    lv_obj_remove_flag(texts, LV_OBJ_FLAG_CLICKABLE);           /* a tap there is one on the row */
    row.time.build(texts, { ui_number_font(), UI_COLOR_TEXT_PRIMARY });
    row.length = ui_made(ui_create_caption(texts, ""));
}

void StartedRows::show(const TimerSession &session)
{
    bool has_any = false;
    for (size_t slot = 0; slot < rows_.size(); slot++) {
        const std::optional<StartedTimer> timer = session.started(slot);
        lv_obj_t *const row = rows_[slot].row;
        if (timer) show(rows_[slot], *timer);
        if (timer.has_value() == lv_obj_has_flag(row, LV_OBJ_FLAG_HIDDEN)) lv_obj_set_flag(row, LV_OBJ_FLAG_HIDDEN, !timer);
        has_any |= timer.has_value();
    }
    if (has_any == lv_obj_has_flag(column_, LV_OBJ_FLAG_HIDDEN)) lv_obj_set_flag(column_, LV_OBJ_FLAG_HIDDEN, !has_any);
}

void StartedRows::show(Row &row, const StartedTimer &timer)
{
    LengthText length;
    write_length_on_one_line(timer.length_s, length);
    row.time.show(timer.seconds_left);
    ui_label_set_text_if_changed(row.length, length);
    ui_label_set_text_if_changed(row.symbol, timer.is_running ? LV_SYMBOL_PAUSE : LV_SYMBOL_PLAY);
}

}   // namespace timer
