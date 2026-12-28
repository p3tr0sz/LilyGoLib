#include "running_view.h"

#include "ui_kit/fonts.h"
#include "ui_kit/labels.h"
#include "ui_kit/made.h"
#include "ui_kit/round_button.h"
#include "ui_kit/spread_page.h"
#include "ui_kit/theme.h"

namespace timer {

static constexpr int32_t RING_SIZE = 220, RING_WIDTH = 12;
static constexpr int32_t FULL_RING = 1000;
static constexpr int32_t FROM_THE_TOP = 270;            /* degrees; 0 is on the right */
static constexpr int32_t BUTTON_SIZE = 88;

void RunningView::build(lv_obj_t *column, lv_event_cb_t cancel, lv_event_cb_t pause_or_resume, void *user_data)
{
    lv_obj_set_style_pad_row(column, 12, 0);
    build_ring(column);
    build_buttons(column, cancel, pause_or_resume, user_data);
}

void RunningView::build_ring(lv_obj_t *column)
{
    ring_ = ui_made(lv_arc_create(column));
    lv_obj_set_size(ring_, RING_SIZE, RING_SIZE);
    lv_arc_set_rotation(ring_, FROM_THE_TOP);
    lv_arc_set_bg_angles(ring_, 0, 360);
    lv_arc_set_range(ring_, 0, FULL_RING);
    lv_arc_set_mode(ring_, LV_ARC_MODE_REVERSE);
    lv_obj_remove_style(ring_, nullptr, LV_PART_KNOB);
    lv_obj_remove_flag(ring_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_width(ring_, RING_WIDTH, 0);
    lv_obj_set_style_arc_width(ring_, RING_WIDTH, LV_PART_INDICATOR);
    take_theme_colors();
    lv_obj_center(time_.build(ring_, { ui_number_font(), UI_COLOR_TEXT_PRIMARY }));
}

void RunningView::take_theme_colors()
{
    lv_obj_set_style_arc_color(ring_, UI_COLOR_CARD_BG, 0);
    lv_obj_set_style_arc_color(ring_, UI_COLOR_ACCENT, LV_PART_INDICATOR);
}

void RunningView::build_buttons(lv_obj_t *column, lv_event_cb_t cancel, lv_event_cb_t pause_or_resume, void *user_data)
{
    lv_obj_t *const row = ui_create_plain_row(column, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, 48, 0);
    lv_obj_t *const cancel_button = ui_made(ui_create_round_button(row, BUTTON_SIZE, RoundButton::Quiet, cancel, user_data));
    ui_made(ui_add_button_text(cancel_button, LV_SYMBOL_CLOSE, ui_symbol_font()));
    lv_obj_t *const main_button = ui_made(ui_create_round_button(row, BUTTON_SIZE, RoundButton::Main, pause_or_resume, user_data));
    main_symbol_ = ui_made(ui_add_button_text(main_button, LV_SYMBOL_PAUSE, ui_symbol_font()));
}

void RunningView::show(const TimerSession &session)
{
    time_.show(session.seconds_left());
    lv_arc_set_value(ring_, static_cast<int32_t>(session.thousandths_left()));
    ui_label_set_text_if_changed(main_symbol_, session.is_running() ? LV_SYMBOL_PAUSE : LV_SYMBOL_PLAY);
}

}   // namespace timer
