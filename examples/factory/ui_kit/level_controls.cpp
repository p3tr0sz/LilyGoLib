#include "level_controls.h"

#include "core/memory/memory_room.h"
#include "feedback.h"
#include "fonts.h"
#include "made.h"
#include "page_slide.h"
#include "round_button.h"
#include "screen_size.h"
#include "spread_page.h"
#include "theme.h"
#include "try_build.h"

#include <utility>

static constexpr size_t ROOM_FOR_TIMER = 1024;

typedef std::function<void(int32_t value)> Hear;

/* From callbacks of LVGL, which no exception may cross. */
static void call(const Hear &hear, int32_t value)
{
    if (!hear) return;
    try {
        hear(value);
    } catch (...) {
        ui_say_no_memory();
    }
}

void LevelControls::build(lv_obj_t *content, const LevelScale &scale, int32_t value, const Listener &listener,
                          LevelControls *&place)
{
    LevelControls *const controls = new LevelControls(scale, value, listener);
    /* First, so they also go with a page that is only built in part. */
    lv_obj_add_event_cb(content, [](lv_event_t *event) {
        delete static_cast<LevelControls *>(lv_event_get_user_data(event));
    }, LV_EVENT_DELETE, controls);
    controls->app_page_ = ui_app_page_of(content);
    lv_obj_add_event_cb(controls->app_page_, [](lv_event_t *event) {
        static_cast<LevelControls *>(lv_event_get_user_data(event))->let_go(PressEnd::None);
    }, ui_app_closing_event(), controls);
    ui_spread_page(content);
    controls->add_steps(content);
    controls->add_bar(content);
    controls->show(value);
    controls->place_ = &place;
    place = controls;
}

/* LVGL deletes the content before what is on it, and a bar that goes while it has the focus or the finger still says so. */
LevelControls::~LevelControls()
{
    forget();
    if (is_gone_) *is_gone_ = true;
    for (lv_obj_t *heard : { app_page_, minus_, plus_, bar_ }) {
        if (heard) lv_obj_remove_event_cb_with_user_data(heard, nullptr, this);
    }
}

void LevelControls::add_steps(lv_obj_t *content)
{
    lv_obj_t *const row = ui_create_plain_row(content, LV_FLEX_ALIGN_SPACE_BETWEEN);
    minus_ = add_step_button(row, LV_SYMBOL_MINUS);
    number_ = ui_made(lv_label_create(row));
    lv_obj_set_style_text_font(number_, ui_number_font(), 0);
    lv_obj_set_style_text_color(number_, UI_COLOR_TEXT_PRIMARY, 0);
    plus_ = add_step_button(row, LV_SYMBOL_PLUS);
}

lv_obj_t *LevelControls::add_step_button(lv_obj_t *parent, const char *symbol)
{
    const int32_t diameter = ui_is_small_screen() ? 60 : 96;
    lv_obj_t *const button = ui_made(ui_create_round_button(parent, diameter, RoundButton::Quiet, nullptr, nullptr));
    lv_obj_remove_local_style_prop(button, LV_STYLE_BORDER_WIDTH, 0);   /* some themes give a card an edge */
    lv_obj_t *const sign = ui_made(ui_add_button_text(button, symbol, ui_symbol_font()));
    lv_obj_set_style_text_color(sign, UI_COLOR_ACCENT, 0);
    for (lv_event_code_t code : { LV_EVENT_PRESSED, LV_EVENT_LONG_PRESSED_REPEAT, LV_EVENT_CLICKED, LV_EVENT_RELEASED,
                                  LV_EVENT_PRESS_LOST, LV_EVENT_INDEV_RESET }) {
        lv_obj_add_event_cb(button, step_cb, code, this);
    }
    return button;
}

/* Half of the knob stands out over either end of the bar, a pixel more at the lower one, and the content would cut it. */
static void keep_knob_inside(lv_obj_t *bar, lv_obj_t *content)
{
    lv_obj_update_layout(content);
    const int32_t stands_out = lv_obj_get_height(bar) / 2 + lv_obj_get_style_pad_left(bar, LV_PART_KNOB) + 1;
    lv_obj_set_style_max_width(bar, lv_obj_get_width(content) - 2 * stands_out, 0);
}

/* Not LV_EVENT_VALUE_CHANGED: LVGL sends that amid its work on the slider, and goes on when a listener deleted the page. */
void LevelControls::add_bar(lv_obj_t *content)
{
    bar_ = ui_made(lv_slider_create(content));
    lv_obj_set_size(bar_, LV_PCT(88), 28);
    lv_obj_set_style_pad_all(bar_, 10, LV_PART_KNOB);
    keep_knob_inside(bar_, content);
    lv_obj_set_ext_click_area(bar_, 24);
    lv_slider_set_range(bar_, scale_.min, scale_.max);
    for (lv_event_code_t code : { LV_EVENT_PRESSING, LV_EVENT_KEY, LV_EVENT_ROTARY, LV_EVENT_RELEASED,
                                  LV_EVENT_PRESS_LOST, LV_EVENT_INDEV_RESET, LV_EVENT_FOCUSED, LV_EVENT_DEFOCUSED }) {
        lv_obj_add_event_cb(bar_, bar_cb, code, this);
    }
}

void LevelControls::show(int32_t value)
{
    value_ = scale_.nearest(value);
    lv_label_set_text(number_, scale_.text(value_).text);
    lv_slider_set_value(bar_, value_, LV_ANIM_OFF);
}

void LevelControls::step_cb(lv_event_t *event)
{
    LevelControls &self = *static_cast<LevelControls *>(lv_event_get_user_data(event));
    const lv_event_code_t code = lv_event_get_code(event);
    if (press_end(code) != PressEnd::None) return self.let_go(press_end(code));
    if (code == LV_EVENT_PRESSED) {
        self.was_held_ = false;
        return;
    }
    if (code == LV_EVENT_LONG_PRESSED_REPEAT) self.was_held_ = true;
    else if (self.was_held_) return;

    const int64_t step = self.scale_.step();
    const bool is_plus = lv_event_get_current_target_obj(event) == self.plus_;
    if (!self.move_to(self.value_ + (is_plus ? step : -step)) || code != LV_EVENT_CLICKED) return;
    ui_feedback(Feedback::Tap);
    self.let_go(PressEnd::None);
}

/* An encoder and keys never let go of the bar as a finger does: there it is a press on it, or the focus going on. A long
 * press only ends the editing, and LVGL says LV_EVENT_FOCUSED again then. LVGL is in the middle of its work on the focus
 * in both and goes on with it, so a listener that closes the page has to wait. When the app closes there is no later. */
void LevelControls::bar_cb(lv_event_t *event)
{
    LevelControls &self = *static_cast<LevelControls *>(lv_event_get_user_data(event));
    const lv_event_code_t code = lv_event_get_code(event);
    if (!self.move_to(lv_slider_get_value(self.bar_))) return;
    const bool is_focus = code == LV_EVENT_FOCUSED || code == LV_EVENT_DEFOCUSED;
    if (is_focus && !ui_is_app_closing(self.bar_)) return self.let_go_soon();
    if (press_end(code) != PressEnd::None || code == LV_EVENT_DEFOCUSED) self.let_go(press_end(code));
}

bool LevelControls::move_to(int64_t wanted)
{
    const int32_t value = scale_.nearest(wanted);
    if (value == value_) return true;
    show(value);
    is_moving_ = true;
    return tell(&LevelListener::moves);
}

/* A finger that lifts after a move feels it, where the app waits for that; the old apps never had it. */
void LevelControls::let_go(PressEnd how)
{
    if (!std::exchange(is_moving_, false)) return;
    if (how == PressEnd::Lifted && listener_ && listener_->let_go) ui_feedback(Feedback::Tap);
    tell(&LevelListener::let_go);
}

/* In the round of LVGL that is just running. When it has no memory, or the app closes before that round, the page being
 * left or the app closing let it go. */
void LevelControls::let_go_soon()
{
    if (!is_moving_ || !memory_has_room_for(HeapToAsk::kPsram, ROOM_FOR_TIMER)) return;
    soon_.reset(lv_timer_create([](lv_timer_t *timer) {
        LevelControls &self = *static_cast<LevelControls *>(lv_timer_get_user_data(timer));
        const OwnedTimer once = std::move(self.soon_);
        self.let_go(PressEnd::None);
    }, 0, this));
}

void LevelControls::leave()
{
    const Listener last = listener_;
    forget();
    if (last && std::exchange(is_moving_, false)) call(last->let_go, value_);
}

void LevelControls::forget()
{
    if (place_) *std::exchange(place_, nullptr) = nullptr;
    listener_.reset();
}

bool LevelControls::tell(Hear LevelListener::*what)
{
    const Listener listener = listener_;        /* the listener may destroy its owner */
    if (!listener) return true;
    bool is_gone = false;
    bool *const outer = std::exchange(is_gone_, &is_gone);
    call(*listener.*what, value_);
    if (!is_gone) is_gone_ = outer;
    else if (outer) *outer = true;
    return !is_gone;
}
