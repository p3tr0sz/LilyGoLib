#include "sd_card_screen.h"

#include "create_screen.h"
#include "ui_kit/made.h"
#include "ui_kit/pressed.h"

namespace sd_card {

static constexpr uint32_t LOOK_MS = 500;           /* two looks see that a card is gone: within a second */
/* Longer than LVGL waits until it draws again: between two steps it does. */
static constexpr uint32_t BETWEEN_STEPS_MS = LV_DEF_REFR_PERIOD + 9;

AppInstance create_screen(CardStorage &storage, Clock clock, const AppMemory &memory)
{
    auto screen = std::make_unique<SdCardScreen>(storage, clock, memory);
    AppInstance instance;
    instance.power = screen.get();
    instance.screen = std::move(screen);
    return instance;
}

void SdCardScreen::build(lv_obj_t *root)
{
    page_ = root;
    status_.build(root, { mount_cb, this });
    test_.build(root, { test_cb, this });
    look_timer_ = ui_start_timer([](lv_timer_t *timer) {
        static_cast<SdCardScreen *>(lv_timer_get_user_data(timer))->look();
    }, LOOK_MS, this);
    step_timer_ = ui_start_timer([](lv_timer_t *timer) {
        static_cast<SdCardScreen *>(lv_timer_get_user_data(timer))->step();
    }, BETWEEN_STEPS_MS, this);
    show_and_go_on();
}

void SdCardScreen::mount_cb(lv_event_t *event)
{
    static_cast<SdCardScreen *>(lv_event_get_user_data(event))->mount_or_stop();
}

void SdCardScreen::test_cb(lv_event_t *event)
{
    static_cast<SdCardScreen *>(lv_event_get_user_data(event))->test_or_stop();
}

void SdCardScreen::mount_or_stop()
{
    if (work_.is_mounting()) work_.stop();
    else work_.start_mount();
    is_drawn_ = false;
    show_and_go_on();
}

void SdCardScreen::test_or_stop()
{
    if (work_.is_testing()) work_.stop();
    else work_.start_test();
    is_drawn_ = false;
    show_and_go_on();
}

void SdCardScreen::look()
{
    work_.look();
    show_and_go_on();
}

/* One round of the timer passes before a step that holds the thread for long: the timer of LVGL that draws can be due in the
 * same round and come after this one. And a mount waits for the finger to be lifted, or half of a tap or swipe would be lost.
 * The steps of a test are short, and one that is not drawn does no harm. */
void SdCardScreen::step()
{
    if (!is_drawn_ || (work_.is_mounting() && ui_is_something_pressed())) {
        is_drawn_ = true;
        return;
    }
    work_.step();
    is_drawn_ = work_.is_testing();
    show_and_go_on();
}

void SdCardScreen::show_and_go_on()
{
    if (!is_dark_) show();
    if (work_.has_next_step()) {
        lv_timer_reset(step_timer_.get());          /* from now: a step can take longer than the time between two */
        lv_timer_resume(step_timer_.get());
    } else {
        lv_timer_pause(step_timer_.get());
    }
}

static lv_obj_t *widget_with_focus()
{
    lv_group_t *const group = lv_group_get_default();
    return group ? lv_group_get_focused(group) : nullptr;
}

static bool is_hidden(const lv_obj_t *widget)
{
    for (; widget; widget = lv_obj_get_parent(widget)) {
        if (lv_obj_has_flag(widget, LV_OBJ_FLAG_HIDDEN)) return true;
    }
    return false;
}

void SdCardScreen::show()
{
    lv_obj_t *const had_focus = widget_with_focus();
    status_.show(work_);
    test_.show(work_);
    if (had_focus && is_hidden(had_focus)) move_focus();
    const Shape shape = { work_.card().is_mounted, work_.has_measured() };
    if (shape.is_mounted != shape_.is_mounted) {
        lv_obj_scroll_to_y(page_, 0, LV_ANIM_OFF);      /* half of the page came or went: what is new is at its top */
    } else if (shape.has_results != shape_.has_results && had_focus) {
        lv_obj_scroll_to_view_recursive(had_focus, LV_ANIM_OFF);        /* these rows push the button down */
    }
    shape_ = shape;
}

/* What had it is hidden now, and LVGL may have moved it already, to any row. It goes to the row that says what happened, or
 * where the rows are for fingers to the next button. */
void SdCardScreen::move_focus()
{
    if (lv_obj_get_group(status_.state_row())) lv_group_focus_obj(status_.state_row());
    else if (is_hidden(widget_with_focus())) lv_group_focus_next(lv_group_get_default());
}

/* What goes on goes on: a mount that is left in the middle would keep the web server from mounting. */
void SdCardScreen::screen_off()
{
    is_dark_ = true;
    lv_timer_pause(look_timer_.get());
}

void SdCardScreen::screen_on()
{
    is_dark_ = false;
    lv_timer_resume(look_timer_.get());
    work_.read_details_again();
    look();
}

}   // namespace sd_card
