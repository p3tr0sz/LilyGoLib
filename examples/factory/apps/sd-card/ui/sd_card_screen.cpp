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

void SdCardScreen::mount_cb(void *self)
{
    static_cast<SdCardScreen *>(self)->mount();
}

void SdCardScreen::test_cb(void *self)
{
    static_cast<SdCardScreen *>(self)->test_or_stop();
}

void SdCardScreen::mount()
{
    work_.start_mount();
    show_and_go_on();
}

/* What the button says: a test that has just ended is not begun again by a tap that was meant to stop it. */
void SdCardScreen::test_or_stop()
{
    if (test_.offers_to_stop()) work_.stop_test();
    else work_.start_test();
    show_and_go_on();
}

void SdCardScreen::look()
{
    work_.look();
    if (display_ != Display::Behind) show_and_go_on();
}

/* A step can hold the thread for long, so there is a round of the timer
 *   - after it, before the page shows what it did: LVGL reads the finger there, and one that came down during the step finds
 *     the button as the person saw it;
 *   - before the next one: the timer of LVGL that draws can be due in the same round and come after this one.
 * The steps of a test are short, so it has the first of them only at its end and the second only at its start. A mount also
 * waits for the finger to be lifted: of a swipe that began during a step LVGL then sees at least the rest. */
void SdCardScreen::step()
{
    if (display_ == Display::Behind) {
        show_and_go_on();
        if (!work_.is_testing()) return;
    } else if (display_ == Display::NotDrawn) {
        display_ = Display::UpToDate;
        return;
    }
    if (work_.is_mounting() && ui_is_something_pressed()) return;
    work_.step();
    display_ = Display::Behind;
    go_on();
}

void SdCardScreen::show_and_go_on()
{
    if (!is_dark_) show();
    display_ = Display::NotDrawn;
    go_on();
}

void SdCardScreen::go_on()
{
    if (work_.has_next_step() || display_ == Display::Behind) {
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

/* Gone, or with nothing to see in its place. */
static bool is_away(const lv_obj_t *widget)
{
    if (lv_obj_has_state(widget, LV_STATE_DISABLED)) return true;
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
    if (had_focus && is_away(had_focus)) move_focus();
    else if (!work_.is_mounting()) give_focus_back();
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
    else if (is_away(widget_with_focus())) lv_group_focus_next(lv_group_get_default());
    waits_with_focus_ = work_.is_mounting() ? widget_with_focus() : nullptr;
}

/* After a mount without success the button is back, and so is the focus, unless the person took it somewhere else. */
void SdCardScreen::give_focus_back()
{
    const bool is_still_there = waits_with_focus_ && widget_with_focus() == waits_with_focus_;
    if (is_still_there && !is_away(status_.mount_button())) lv_group_focus_obj(status_.mount_button());
    waits_with_focus_ = nullptr;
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
    work_.look();
    show_and_go_on();
}

}   // namespace sd_card
