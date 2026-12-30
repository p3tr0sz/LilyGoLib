#include "timer_screen.h"

#include "apps/timer/domain/presets.h"
#include "column.h"
#include "create_screen.h"
#include "length_buttons.h"
#include "ui_kit/feedback.h"
#include "ui_kit/made.h"
#include "ui_kit/pills.h"
#include "ui_kit/toast.h"

namespace timer {

static constexpr uint32_t REFRESH_MS = 200;
static constexpr int32_t WHEEL_WIDTH = 110;

AppInstance create_screen(Countdowns &timers)
{
    auto screen = std::make_unique<TimerScreen>(timers);
    AppInstance instance;
    instance.theme = screen.get();
    instance.power = screen.get();
    instance.screen = std::move(screen);
    return instance;
}

void TimerScreen::build(lv_obj_t *root)
{
    build_lengths(root);
    build_running(root);
    refresh_ = ui_start_timer([](lv_timer_t *timer) {
        static_cast<TimerScreen *>(lv_timer_get_user_data(timer))->show();
    }, REFRESH_MS, this);
    show();
}

void TimerScreen::build_running(lv_obj_t *page)
{
    started_ = add_column(page);
    lv_obj_add_flag(started_, LV_OBJ_FLAG_HIDDEN);
    running_.build(started_, { [](lv_event_t *event) { self_of(event).cancel(); },
                               [](lv_event_t *event) { self_of(event).make_small(); },
                               [](lv_event_t *event) { self_of(event).pause_or_resume(); } }, this);
}

void TimerScreen::build_lengths(lv_obj_t *page)
{
    lengths_ = add_column(page);
    rows_.build(lengths_, [](lv_event_t *event) { self_of(event).look_at(StartedRows::slot_of(event)); },
                [](lv_event_t *event) { self_of(event).pause_or_resume(StartedRows::slot_of(event)); }, this);
    lv_obj_t *const presets = add_length_grid(lengths_, 8, 16);
    const int32_t button_size = length_button_size(presets);
    for (const uint32_t seconds : PRESETS_S) add_length_button(presets, button_size, seconds, length_cb, this);
    recent_.build(lengths_, button_size, session_.recent_lengths(), length_cb, this);
    lv_obj_t *const below = add_column(lengths_);
    lv_obj_set_style_pad_top(below, 16, 0);
    ui_made(ui_create_action_pill(below, "Custom", custom_cb, this));
}

void TimerScreen::length_cb(lv_event_t *event)
{
    self_of(event).start(tapped_length_s(event));
}

void TimerScreen::custom_cb(lv_event_t *event)
{
    self_of(event).open_custom(lv_event_get_current_target_obj(event));
}

void TimerScreen::open_custom(lv_obj_t *from)
{
    const int32_t length = static_cast<int32_t>(session_.suggested_length_s());
    custom_.open(from, "Custom timer", LV_SYMBOL_PLAY,
                 { Wheel::of_numbers(0, 24, length / 3600, WHEEL_WIDTH), Wheel::of_numbers(0, 60, length / 60 % 60, WHEEL_WIDTH),
                   Wheel::of_numbers(0, 60, length % 60, WHEEL_WIDTH) },
                 BetweenWheels::Colon);
}

void TimerScreen::start_custom()
{
    const uint32_t seconds = static_cast<uint32_t>(custom_.value(0) * 3600 + custom_.value(1) * 60 + custom_.value(2));
    if (seconds == 0) return ui_toast("Pick a time first");
    start(seconds);
    custom_.close();
}

void TimerScreen::start(uint32_t seconds)
{
    if (!session_.start(seconds)) return ui_toast("No more timers at once");        /* all lengths to pick are possible */
    ui_feedback(Feedback::Start);
    show();
}

void TimerScreen::feel(const std::optional<StartedTimer> &changed)
{
    ui_feedback(changed && changed->is_running ? Feedback::Start : Feedback::Stop);
}

void TimerScreen::pause_or_resume()
{
    session_.pause_or_resume();
    feel(session_.looked_at());
    show();
}

void TimerScreen::pause_or_resume(size_t slot)
{
    session_.pause_or_resume(slot);
    feel(session_.started(slot));
    show();
}

void TimerScreen::cancel()
{
    session_.cancel();
    ui_feedback(Feedback::Stop);
    show();
}

void TimerScreen::look_at(size_t slot)
{
    session_.look_at(slot);
    show();
}

void TimerScreen::make_small()
{
    session_.look_away();
    show();
}

void TimerScreen::show()
{
    const std::optional<StartedTimer> large = session_.looked_at();
    if (large) {
        running_.show(*large);
    } else {
        rows_.show(session_);
        recent_.show(session_.recent_lengths());        /* what was started last may be a new one */
    }
    if (large.has_value() == lv_obj_has_flag(started_, LV_OBJ_FLAG_HIDDEN)) change_view(large.has_value());
    if (session_.is_any_running()) lv_timer_resume(refresh_.get());
    else lv_timer_pause(refresh_.get());
}

/* Each view begins at its top, also when the other one was scrolled. Only for a change: with the light after the dark the
 * lengths are where the person left them. */
void TimerScreen::change_view(bool is_one_large)
{
    lv_obj_set_flag(lengths_, LV_OBJ_FLAG_HIDDEN, is_one_large);
    lv_obj_set_flag(started_, LV_OBJ_FLAG_HIDDEN, !is_one_large);
    lv_obj_scroll_to_y(lv_obj_get_parent(lengths_), 0, LV_ANIM_OFF);
}

void TimerScreen::screen_off()
{
    lv_timer_pause(refresh_.get());
}

}   // namespace timer
