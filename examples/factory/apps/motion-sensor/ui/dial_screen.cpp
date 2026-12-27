#include "dial_screen.h"

#include "angle_numbers.h"
#include "dial.h"
#include "ui_kit/cards.h"
#include "ui_kit/fonts.h"
#include "ui_kit/labels.h"
#include "ui_kit/owned.h"

namespace motion_sensor {

namespace {

constexpr uint32_t REFRESH_MS = 100;

class DialScreen final : public AppScreen, public ThemeListener, public PowerListener {
public:
    explicit DialScreen(MotionSensor &sensor) : motion_(sensor) {}

    void build(lv_obj_t *root) override;
    void theme_changed() override;
    void screen_off() override { lv_timer_pause(timer_.get()); }
    void screen_on() override;

private:
    void refresh();
    void show_whether_it_answers();

    const MotionSubscription motion_;
    Dial dial_;
    AngleNumbers numbers_;
    lv_obj_t *no_answer_ = nullptr;
    OwnedTimer timer_;
};

void DialScreen::build(lv_obj_t *root)
{
    lv_obj_t *card = ui_made(ui_create_card(root, nullptr));
    lv_obj_set_height(card, LV_PCT(100));
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    dial_.build(card);
    numbers_.build(card, { ui_symbol_font(), ui_button_font() });
    no_answer_ = ui_made(ui_create_note(card, "The motion sensor does not answer."));
    lv_obj_set_style_text_align(no_answer_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_add_flag(no_answer_, LV_OBJ_FLAG_HIDDEN);

    theme_changed();
    refresh();
    timer_ = ui_start_timer([](lv_timer_t *timer) {
        static_cast<DialScreen *>(lv_timer_get_user_data(timer))->refresh();
    }, REFRESH_MS, this);
}

void DialScreen::theme_changed()
{
    dial_.take_colors_of_theme();
    numbers_.take_colors_of_theme();
}

void DialScreen::screen_on()
{
    refresh();
    lv_timer_resume(timer_.get());
}

void DialScreen::refresh()
{
    const MotionSnapshot now = motion_.read();
    show_whether_it_answers();
    numbers_.show(now);
    if (now.is_valid) dial_.show(now.roll, now.pitch);
}

void DialScreen::show_whether_it_answers()
{
    const bool answers = motion_.is_on();
    if (lv_obj_has_flag(no_answer_, LV_OBJ_FLAG_HIDDEN) == answers) return;
    lv_obj_set_flag(no_answer_, LV_OBJ_FLAG_HIDDEN, answers);
    lv_obj_set_flag(dial_.widget(), LV_OBJ_FLAG_HIDDEN, !answers);
    lv_obj_set_flag(numbers_.widget(), LV_OBJ_FLAG_HIDDEN, !answers);
}

}   // namespace

AppInstance create_dial_screen(MotionSensor &sensor)
{
    auto screen = std::make_unique<DialScreen>(sensor);
    AppInstance instance;
    instance.theme = screen.get();
    instance.power = screen.get();
    instance.screen = std::move(screen);
    return instance;
}

}   // namespace motion_sensor
