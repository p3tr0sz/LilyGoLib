#include "app_host.h"

#include "services/background_task/background_task.h"
#include "ui_kit/page.h"

#include <new>
#include <utility>

/* The page's back callback carries no user data; only one app is open at a time. */
static AppHost *s_page_owner = nullptr;

/* false: the app threw. Exceptions end here, before they reach LVGL. */
template <typename Call> bool AppHost::call_app(Call call)
{
    const bool was_in_app = in_app_;
    in_app_ = true;
    bool returned = true;
    try {
        call();
    } catch (...) {
        returned = false;
    }
    in_app_ = was_in_app;
    return returned;
}

bool AppHost::is_wrong_thread(const char *call)
{
    if (stage_.is_ui_thread()) return false;
    stage_.log_refused(call, "not on the UI thread");
    return true;
}

bool AppHost::open(const AppDescription &app)
{
    if (is_wrong_thread("open")) return false;
    lv_obj_t *area = stage_.area();
    if (!area || app_ || in_app_) return false;
    if (!stage_.take_resources(app) || !take_memory(app)) return false;

    app_ = &app;
    stage_.before_build(app);
    if (!call_app([&] { build(area); })) {
        fail();
    } else if (std::exchange(close_when_returned_, false)) {
        leave();
    } else {
        presses_.forget();
        stage_.show_app();
    }
    return true;
}

/* After the resources: Wi-Fi that pauses for Bluetooth leaves room that counts. */
bool AppHost::take_memory(const AppDescription &app)
{
    MemoryRefusal refusal;
    if (memory_.take(app, refusal)) return true;
    stage_.say_refused(app, refusal.text);
    stage_.give_back_resources();
    return false;
}

/* nullptr: the app makes its own. */
lv_obj_t *AppHost::make_page(lv_obj_t *area)
{
    s_page_owner = this;
    switch (app_->frame) {
    case AppFrame::TitledPage:  return ui_create_app_page(area, app_->name, page_back_cb);
    case AppFrame::WholeScreen: return ui_create_bare_page(area, page_back_cb);
    case AppFrame::OldApp:      return nullptr;
    }
    return nullptr;
}

void AppHost::build(lv_obj_t *area)
{
    page_ = make_page(area);
    instance_ = app_->create({ memory_.buffers(), *this, installed_ });
    if (!instance_.screen) throw std::bad_alloc();
    instance_.screen->build(page_ ? page_ : area);
}

void AppHost::close()
{
    if (is_wrong_thread("close") || !app_ || is_close_asked_) return;
    memory_.free_reserve();         /* closing begins: to run something soon already takes memory of LVGL */
    is_close_asked_ = stage_.run_soon(close_job, this);
    if (is_close_asked_) return;
    memory_.keep_reserve();
    stage_.log_refused("close", "no memory for it");
}

/* The app may be gone by now, and another one open: that one was not asked to close. */
void AppHost::close_job(void *host)
{
    AppHost &self = *static_cast<AppHost *>(host);
    if (self.is_close_asked_) self.close_old_app();
}

void AppHost::close_old_app()
{
    if (is_wrong_thread("close") || !app_) return;
    if (in_app_) {
        close_when_returned_ = true;
        return;
    }
    leave();
}

void AppHost::page_back_cb(lv_event_t *)
{
    if (s_page_owner) s_page_owner->back();
}

void AppHost::back()
{
    if (!app_ || in_app_) return;
    bool handled = false;
    if (!call_app([&] { handled = instance_.back && instance_.back->handle_back(); })) {
        fail();
    } else if (std::exchange(close_when_returned_, false) || !handled) {
        leave();
    }
}

/* News for the app. One that throws here stays open: its page is still whole. */
template <typename Call> void AppHost::tell_app(Call call)
{
    call_app(call);
    if (!in_app_ && std::exchange(close_when_returned_, false)) leave();
}

void AppHost::theme_changed()
{
    if (!is_wrong_thread("theme_changed") && instance_.theme) tell_app([&] { instance_.theme->theme_changed(); });
}

void AppHost::screen_off()
{
    if (!is_wrong_thread("screen_off") && instance_.power) tell_app([&] { instance_.power->screen_off(); });
}

/* A press in the dark is what lights the display. */
void AppHost::screen_on()
{
    if (is_wrong_thread("screen_on")) return;
    presses_.forget();
    if (instance_.power) tell_app([&] { instance_.power->screen_on(); });
}

/* Also for a moment after: a click is reported 300 ms after the press, which may be what took the cover away. */
bool AppHost::are_buttons_taken()
{
    static constexpr uint32_t UNTIL_IT_IS_REPORTED_MS = 500;
    if (stage_.are_buttons_taken()) taken_at_ms_ = clock_();
    else if (taken_at_ms_ && clock_() - *taken_at_ms_ >= UNTIL_IT_IS_REPORTED_MS) taken_at_ms_.reset();
    return taken_at_ms_.has_value();
}

bool AppHost::is_for_app(const PressedButton &pressed)
{
    if (!instance_.buttons || is_close_asked_ || stage_.is_dark() || are_buttons_taken()) return false;
    return pressed.button != AppButton::Power || pressed.press != ButtonPress::LongPress;
}

/* On the clock page too: there no app is seen, but the shell is. */
bool AppHost::is_for_shell()
{
    return !is_close_asked_ && !stage_.is_dark() && (stage_.is_locked() || !are_buttons_taken());
}

void AppHost::pass_buttons_on()
{
    if (is_wrong_thread("pass_buttons_on") || in_app_) return;
    are_buttons_taken();        /* looks also when nothing is pressed: by then the cover may be gone */
    PressedButton pressed;
    while (presses_.take(pressed)) {
        bool is_handled = false;
        if (is_for_app(pressed)) {
            is_handled = true;          /* also by one that throws */
            tell_app([&] { is_handled = instance_.buttons->handle_button(pressed.button, pressed.press); });
        }
        if (!is_handled && is_for_shell()) stage_.button_left_over(pressed.button, pressed.press);
    }
}

/* The app's callbacks get pointers into the app. LVGL calls them when a widget loses the focus or the finger, and that
 * happens first, while the app is there to hear it: as in every call into the app, a close asked now changes nothing.
 * Deleting the page then only tells its widgets so, which check_architecture.py does not let an app listen to. */
ClosingTime AppHost::destroy_app()
{
    ClosingTime closing(*app_, clock_);
    const SharedStopLimit for_all_its_tasks(BackgroundTask::LONGEST_STOP);
    memory_.free_reserve();     /* first of all: letting go of the page already takes memory of LVGL */
    if (page_) call_app([this] { ui_release_app_page(page_); });
    app_ = nullptr;             /* whatever asks for a close looks at it first */
    close_when_returned_ = false;
    is_close_asked_ = false;
    std::unique_ptr<AppScreen> screen = std::move(instance_.screen);
    instance_ = AppInstance();
    in_app_ = true;             /* no try: a destructor that throws ends the firmware anyway */
    screen.reset();
    in_app_ = false;
    if (page_) ui_destroy_app_page(std::exchange(page_, nullptr));
    closing.app_is_gone();
    return closing;
}

/* The buffers only now that the page is gone: a canvas on it may still have pointed into one. */
void AppHost::return_to_launcher(const ClosingTime &closing)
{
    memory_.give_back();
    stage_.give_back_resources();
    stage_.show_launcher();
    closing.launcher_is_back(stage_);
}

void AppHost::leave()
{
    return_to_launcher(destroy_app());
}

void AppHost::fail()
{
    const ClosingTime closing = destroy_app();
    stage_.clear_area();
    return_to_launcher(closing);
    stage_.say_app_stopped(closing.app);
}
