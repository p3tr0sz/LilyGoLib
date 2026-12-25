#include "app_host.h"

#include "ui_kit/page.h"

#include <new>
#include <stdio.h>
#include <utility>

namespace {

/* Declared buffers come with the resource rules; until then an app gets none. */
class NoMemory final : public AppMemory {
public:
    void *buffer(size_t) const override { return nullptr; }
};

const NoMemory NO_MEMORY;

/* The page's back callback carries no user data; only one titled page is open at a time. */
AppHost *s_page_owner = nullptr;

}   // namespace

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
    if (!stage_.take_resources(app)) return false;

    app_ = &app;
    stage_.before_build(app);
    if (!call_app([&] { build(area); })) {
        fail();
    } else if (std::exchange(close_when_returned_, false)) {
        leave();
    } else {
        stage_.show_app();
    }
    return true;
}

void AppHost::build(lv_obj_t *area)
{
    lv_obj_t *root = area;
    if (app_->frame == AppFrame::TitledPage) {
        s_page_owner = this;
        page_ = ui_create_app_page(area, app_->name, page_back_cb);
        root = page_;
    }
    instance_ = app_->create({ NO_MEMORY, *this });
    if (!instance_.screen) throw std::bad_alloc();
    if (instance_.buttons) log_unheard_buttons();
    instance_.screen->build(root);
}

void AppHost::log_unheard_buttons()
{
    char reason[64];
    snprintf(reason, sizeof(reason), "not passed on to '%s' yet", app_->id);
    stage_.log_refused("handle_button", reason);
}

void AppHost::close()
{
    if (is_wrong_thread("close") || !app_ || is_close_asked_) return;
    is_close_asked_ = stage_.run_soon(close_job, this);
    if (!is_close_asked_) stage_.log_refused("close", "no memory for it");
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

void AppHost::screen_on()
{
    if (!is_wrong_thread("screen_on") && instance_.power) tell_app([&] { instance_.power->screen_on(); });
}

/* Everything that asks for a close looks at app_ first, so from here on a request does nothing. */
void AppHost::destroy_app()
{
    app_ = nullptr;
    close_when_returned_ = false;
    is_close_asked_ = false;
    std::unique_ptr<AppScreen> screen = std::move(instance_.screen);
    instance_ = AppInstance();
    in_app_ = true;             /* no try: a destructor that throws ends the firmware anyway */
    screen.reset();
    in_app_ = false;
    if (page_) ui_destroy_app_page(std::exchange(page_, nullptr));
}

void AppHost::return_to_launcher()
{
    stage_.give_back_resources();
    stage_.show_launcher();
}

void AppHost::leave()
{
    destroy_app();
    return_to_launcher();
}

void AppHost::fail()
{
    const AppDescription &app = *app_;
    destroy_app();
    stage_.clear_area();
    return_to_launcher();
    stage_.say_app_stopped(app);
}
