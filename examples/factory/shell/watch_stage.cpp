#include "watch_stage.h"

#include "cover.h"
#include "core/lifecycle/lifecycle_log.h"
#include "core/lifecycle/open_app_lease.h"
#include "core/lifecycle/ram_watch.h"
#include "ui_kit/feedback.h"
#include "ui_kit/key_holder.h"
#include "ui_kit/page_move.h"

#include <cstdio>

static constexpr uint32_t LAUNCHER_ROW = 0, APP_ROW = 1;

void WatchStage::log_refused(const char *call, const char *reason)
{
    char line[96];
    snprintf(line, sizeof(line), "app host: %s refused, %s", call, reason);
    lifecycle_log(line);
}

bool WatchStage::run_soon(void (*job)(void *), void *user_data)
{
    return lv_async_call(job, user_data) == LV_RESULT_OK;
}

lv_obj_t *WatchStage::launcher_tile() const
{
    return lv_obj_get_child(screen_.tiles, LAUNCHER_ROW);
}

lv_obj_t *WatchStage::app_tile() const
{
    return lv_obj_get_child(screen_.tiles, APP_ROW);
}

void WatchStage::start(const LauncherScreen &screen)
{
    screen_ = screen;
    lv_obj_set_scrollbar_mode(app_tile(), LV_SCROLLBAR_MODE_OFF);       /* a page moved aside sticks out of it */
    lv_obj_add_event_cb(app_tile(), [](lv_event_t *event) {
        static_cast<WatchStage *>(lv_event_get_user_data(event))->page_leaves_place(static_cast<lv_obj_t *>(lv_event_get_param(event)));
    }, ui_page_leaves_place_event(), this);
    lv_obj_add_event_cb(app_tile(), [](lv_event_t *event) {
        static_cast<WatchStage *>(lv_event_get_user_data(event))->take_launcher_from_under_app();
    }, ui_page_is_in_place_event(), this);
}

/* The tile of the app is drawn over the launcher's, and nothing but the page is in it. */
void WatchStage::page_leaves_place(lv_obj_t *page)
{
    if (lv_tileview_get_tile_active(screen_.tiles) != app_tile() || ui_does_back_stay_in_app(page)) return;
    parts_.launcher_shows();
    is_launcher_under_app_ = true;
    lv_obj_set_y(launcher_tile(), LV_PCT(100 * APP_ROW));
}

void WatchStage::take_launcher_from_under_app()
{
    if (!is_launcher_under_app_) return;
    is_launcher_under_app_ = false;
    lv_obj_set_y(launcher_tile(), LV_PCT(100 * LAUNCHER_ROW));
}

lv_obj_t *WatchStage::area()
{
    return screen_.tiles && !lv_obj_has_flag(screen_.tiles, LV_OBJ_FLAG_HIDDEN) ? app_tile() : nullptr;
}

/* While the screen is locked, the clock lies where the app was. */
bool WatchStage::are_buttons_taken()
{
    return !area() || is_app_covered() || parts_.is_button_awaited();
}

bool WatchStage::is_locked()
{
    return !area() && !is_app_covered() && !parts_.is_button_awaited();
}

bool WatchStage::take_resources(const AppDescription &app)
{
    ram_watch_app_opened(app.name);     /* the Memory page shows it */
    resource_error_t error;
    if (open_app_lease_take(app.name, app.resources, &error)) return true;
    say_refused(app, error.message);
    return false;
}

void WatchStage::say_refused(const AppDescription &app, const char *reason)
{
    ram_watch_app_refused(reason);
    parts_.say_refused(app.name, reason);
}

void WatchStage::before_build(const AppDescription &app)
{
    ui_set_default_group(screen_.app_keys);
    ui_feedback(Feedback::Tap);
    parts_.note_open_app(app.id);
    parts_.wear_accent_of(app.category);        /* what the app builds has it */
}

void WatchStage::show_tile(uint32_t row, lv_dir_t from)
{
    const bool changes = lv_tileview_get_tile_active(screen_.tiles) != lv_obj_get_child(screen_.tiles, static_cast<int32_t>(row));
    const bool is_seen_already = row == LAUNCHER_ROW && is_launcher_under_app_;     /* the page has slid off it */
    take_launcher_from_under_app();
    lv_tileview_set_tile_by_index(screen_.tiles, 0, row, LV_ANIM_OFF);
    if (changes && !is_seen_already && !parts_.is_dark()) parts_.wipe_in(from);     /* in the dark the light would come on halfway through */
}

void WatchStage::show_app()
{
    show_tile(APP_ROW, LV_DIR_RIGHT);
    for (lv_timer_t *timer : screen_.resting) {
        if (timer) lv_timer_pause(timer);
    }
}

void WatchStage::give_back_resources()
{
    open_app_lease_return();
    ram_watch_app_closed();             /* what the app and its resources gave back */
    parts_.note_open_app(nullptr);
}

void WatchStage::show_launcher()
{
    ui_set_default_group(screen_.launcher_keys);
    parts_.launcher_returns();
    show_tile(LAUNCHER_ROW, LV_DIR_LEFT);       /* back is a swipe to the right: the launcher comes in from the left */
    for (lv_timer_t *timer : screen_.resting) {
        if (timer) lv_timer_resume(timer);
    }
    lv_display_trigger_activity(nullptr);
    ui_feedback(Feedback::Tap);
}

void WatchStage::log_slow_closing(const AppDescription &app, uint32_t total_ms, uint32_t app_ms)
{
    char line[128];
    snprintf(line, sizeof(line), "slow closing: '%s' took %u ms, %u of them its own", app.name,
             static_cast<unsigned>(total_ms), static_cast<unsigned>(app_ms));
    lifecycle_log(line);
}

void WatchStage::clear_area()
{
    lv_obj_clean(app_tile());
    parts_.note_open_app(nullptr);
    parts_.take_accent_off();
}
