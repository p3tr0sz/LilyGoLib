#include "steps_screen.h"

#include "create_screen.h"
#include "ui_kit/cards.h"
#include "ui_kit/fonts.h"
#include "ui_kit/labels.h"
#include "ui_kit/pills.h"
#include "ui_kit/theme.h"
#include "ui_kit/toast.h"

namespace steps {

static constexpr uint32_t REFRESH_MS = 1000;

AppInstance create_screen(StepCounter &counter)
{
    auto screen = std::make_unique<StepsScreen>(counter);
    AppInstance instance;
    instance.power = screen.get();
    instance.screen = std::move(screen);
    return instance;
}

void StepsScreen::build(lv_obj_t *root)
{
    lv_obj_set_flex_align(root, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    today_ = ui_made(lv_label_create(root));
    lv_obj_set_style_text_font(today_, ui_number_font(), 0);
    lv_obj_set_style_text_color(today_, UI_COLOR_TEXT_PRIMARY, 0);
    days_.build(root);
    build_switched_off(root);
    show();
    refresh_ = ui_start_timer([](lv_timer_t *timer) {
        static_cast<StepsScreen *>(lv_timer_get_user_data(timer))->show();
    }, REFRESH_MS, this);
}

void StepsScreen::build_switched_off(lv_obj_t *root)
{
    switched_off_ = ui_made(ui_create_card(root, nullptr));
    lv_obj_t *const note = ui_made(ui_create_note(switched_off_, "Counting steps is switched off."));
    lv_obj_set_style_text_align(note, LV_TEXT_ALIGN_CENTER, 0);
    ui_made(ui_create_action_pill(switched_off_, "Count steps", [](lv_event_t *event) {
        static_cast<StepsScreen *>(lv_event_get_user_data(event))->switch_on();
    }, this));
}

void StepsScreen::switch_on()
{
    if (!counter_.switch_on()) ui_toast("The switch was not saved");
    show();
}

/* Only a change: LVGL lays the page out and draws it again even when the flag stays. */
static void show_if(lv_obj_t *widget, bool is_shown)
{
    if (lv_obj_has_flag(widget, LV_OBJ_FLAG_HIDDEN) == is_shown) lv_obj_set_flag(widget, LV_OBJ_FLAG_HIDDEN, !is_shown);
}

void StepsScreen::show()
{
    const bool is_on = counter_.is_on();
    const std::optional<LastDays> days = is_on ? counter_.last_days() : std::nullopt;
    show_if(switched_off_, !is_on);
    show_if(today_, is_on);
    show_if(days_.widget(), days.has_value());
    if (days) days_.show(*days);
    if (!is_on) return;
    const std::optional<uint32_t> today = counter_.today();
    char number[12] = "--";
    if (today) lv_snprintf(number, sizeof(number), "%" LV_PRIu32, *today);
    ui_label_set_text_if_changed(today_, number);
}

void StepsScreen::screen_on()
{
    show();
    lv_timer_resume(refresh_.get());
}

}   // namespace steps
