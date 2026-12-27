#include "stopwatch_screen.h"

#include "create_screen.h"
#include "ui_kit/fonts.h"
#include "ui_kit/made.h"
#include "ui_kit/round_button.h"
#include "ui_kit/toast.h"

LV_IMAGE_DECLARE(img_watch_lap);
LV_IMAGE_DECLARE(img_watch_reset);

namespace stopwatch {

static constexpr uint32_t REFRESH_MS = 50;
static constexpr int32_t BUTTON_SIZE = 96;

AppInstance create_screen(LapStopwatch &stopwatch, Haptics &haptics)
{
    auto screen = std::make_unique<StopwatchScreen>(stopwatch, haptics);
    AppInstance instance;
    instance.power = screen.get();
    instance.screen = std::move(screen);
    return instance;
}

static lv_obj_t *add_row(lv_obj_t *page)
{
    lv_obj_t *row = ui_made(lv_obj_create(page));
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);
    return row;
}

void StopwatchScreen::build(lv_obj_t *root)
{
    lv_obj_set_flex_align(root, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(root, 20, 0);
    time_.build(add_row(root));
    build_buttons(add_row(root));
    laps_.build(root, stopwatch_);
    refresh_ = ui_start_timer([](lv_timer_t *timer) {
        StopwatchScreen &self = *static_cast<StopwatchScreen *>(lv_timer_get_user_data(timer));
        self.time_.show(self.stopwatch_.elapsed_ms());
    }, REFRESH_MS, this);
    show();
}

void StopwatchScreen::build_buttons(lv_obj_t *row)
{
    lv_obj_set_style_pad_column(row, 48, 0);
    left_button_ = ui_made(ui_create_round_button(row, BUTTON_SIZE, RoundButton::Quiet, [](lv_event_t *event) {
        static_cast<StopwatchScreen *>(lv_event_get_user_data(event))->lap_or_reset();
    }, this));
    left_icon_ = ui_made(ui_add_button_icon(left_button_, &img_watch_lap));
    lv_obj_t *main_button = ui_made(ui_create_round_button(row, BUTTON_SIZE, RoundButton::Main, [](lv_event_t *event) {
        static_cast<StopwatchScreen *>(lv_event_get_user_data(event))->start_or_pause();
    }, this));
    main_icon_ = ui_made(ui_add_button_text(main_button, LV_SYMBOL_PLAY, ui_symbol_font()));
}

void StopwatchScreen::start_or_pause()
{
    if (stopwatch_.is_running()) stopwatch_.pause();
    else stopwatch_.start();
    haptics_.play(stopwatch_.is_running() ? Haptic::Start : Haptic::Stop);
    show();
}

void StopwatchScreen::lap_or_reset()
{
    if (!stopwatch_.is_running()) {
        stopwatch_.reset();
        laps_.clear();
    } else if (stopwatch_.lap_count() == LapStopwatch::MOST_LAPS) {
        ui_toast("Lap list is full");
    } else {
        laps_.take_lap(stopwatch_);
    }
    haptics_.play(Haptic::Tap);
    show();
}

void StopwatchScreen::show()
{
    time_.show(stopwatch_.elapsed_ms());
    show_buttons();
    if (stopwatch_.is_running()) lv_timer_resume(refresh_.get());
    else lv_timer_pause(refresh_.get());
}

void StopwatchScreen::show_buttons()
{
    const bool is_running = stopwatch_.is_running();
    const bool is_at_zero = !is_running && stopwatch_.elapsed_ms() == 0;
    lv_label_set_text(main_icon_, is_running ? LV_SYMBOL_PAUSE : LV_SYMBOL_PLAY);
    lv_image_set_src(left_icon_, is_running || is_at_zero ? &img_watch_lap : &img_watch_reset);
    ui_round_button_set_idle(left_button_, is_at_zero);
}

void StopwatchScreen::screen_off()
{
    lv_timer_pause(refresh_.get());
}

void StopwatchScreen::screen_on()
{
    show();
}

}   // namespace stopwatch
