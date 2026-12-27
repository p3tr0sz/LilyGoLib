#include "dial_screen.h"

#include "dial.h"
#include "ui_kit/cards.h"
#include "ui_kit/fonts.h"
#include "ui_kit/labels.h"
#include "ui_kit/owned.h"
#include "ui_kit/theme.h"

#include <cstdio>

namespace motion_sensor {

namespace {

constexpr uint32_t REFRESH_MS = 100;
constexpr int32_t LEAST_ROOM = 8;       /* above and below the column of numbers */

class DialScreen final : public AppScreen, public ThemeListener, public PowerListener {
public:
    explicit DialScreen(MotionSensor &sensor) : motion_(sensor) {}

    void build(lv_obj_t *root) override;
    void theme_changed() override;
    void screen_off() override { lv_timer_pause(timer_.get()); }
    void screen_on() override;

private:
    void build_numbers(lv_obj_t *card);
    lv_obj_t *add_number(const char *name);
    void fit_numbers_into(lv_obj_t *card);
    void refresh();
    void show_whether_it_answers();

    const MotionSubscription motion_;
    Dial dial_;
    lv_obj_t *numbers_ = nullptr;
    lv_obj_t *roll_ = nullptr, *pitch_ = nullptr, *heading_ = nullptr;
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
    build_numbers(card);
    no_answer_ = ui_made(ui_create_note(card, "The motion sensor does not answer."));
    lv_obj_set_style_text_align(no_answer_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_add_flag(no_answer_, LV_OBJ_FLAG_HIDDEN);

    theme_changed();
    refresh();
    timer_ = ui_start_timer([](lv_timer_t *timer) {
        static_cast<DialScreen *>(lv_timer_get_user_data(timer))->refresh();
    }, REFRESH_MS, this);
}

void DialScreen::build_numbers(lv_obj_t *card)
{
    numbers_ = ui_made(lv_obj_create(card));
    lv_obj_remove_style_all(numbers_);
    lv_obj_set_size(numbers_, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(numbers_, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(numbers_, 2, 0);
    lv_obj_remove_flag(numbers_, LV_OBJ_FLAG_CLICKABLE);

    roll_ = add_number("Roll");
    pitch_ = add_number("Pitch");
    heading_ = add_number("Heading");
    fit_numbers_into(card);
}

void DialScreen::fit_numbers_into(lv_obj_t *card)
{
    lv_obj_update_layout(card);
    if (lv_obj_get_height(numbers_) + 2 * LEAST_ROOM <= lv_obj_get_height(card)) return;
    for (lv_obj_t *number : { roll_, pitch_, heading_ }) lv_obj_set_style_text_font(number, ui_button_font(), 0);
}

lv_obj_t *DialScreen::add_number(const char *name)
{
    const bool is_first = lv_obj_get_child_count(numbers_) == 0;
    lv_obj_t *caption = ui_made(ui_create_caption(numbers_, name));
    if (!is_first) lv_obj_set_style_pad_top(caption, 8, 0);
    lv_obj_t *number = ui_made(lv_label_create(numbers_));
    lv_obj_set_style_text_font(number, ui_symbol_font(), 0);
    return number;
}

void DialScreen::theme_changed()
{
    dial_.take_colors_of_theme();
    for (lv_obj_t *number : { roll_, pitch_, heading_ }) lv_obj_set_style_text_color(number, UI_COLOR_ACCENT, 0);
}

void DialScreen::screen_on()
{
    refresh();
    lv_timer_resume(timer_.get());
}

static void show_angle(lv_obj_t *number, float degrees)
{
    char text[16];
    snprintf(text, sizeof(text), "%.1f", degrees);
    ui_label_set_text_if_changed(number, text);
}

void DialScreen::refresh()
{
    const MotionSnapshot now = motion_.read();
    show_whether_it_answers();
    if (!now.is_valid) {
        for (lv_obj_t *number : { roll_, pitch_, heading_ }) ui_label_set_text_if_changed(number, "--");
        return;
    }
    show_angle(roll_, now.roll);
    show_angle(pitch_, now.pitch);
    show_angle(heading_, now.heading);
    dial_.show(now.roll, now.pitch);
}

void DialScreen::show_whether_it_answers()
{
    const bool answers = motion_.is_on();
    if (lv_obj_has_flag(no_answer_, LV_OBJ_FLAG_HIDDEN) == answers) return;
    lv_obj_set_flag(no_answer_, LV_OBJ_FLAG_HIDDEN, answers);
    lv_obj_set_flag(dial_.widget(), LV_OBJ_FLAG_HIDDEN, !answers);
    lv_obj_set_flag(numbers_, LV_OBJ_FLAG_HIDDEN, !answers);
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
