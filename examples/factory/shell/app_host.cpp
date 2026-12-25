#include "app_host.h"

#include "ui_kit/page.h"

#include <new>
#include <utility>

namespace {

/* Declared buffers come with the resource rules; until then an app gets none. */
class NoMemory final : public AppMemory {
public:
    void *buffer(size_t) const override { return nullptr; }
};

const NoMemory NO_MEMORY;
const AppContext CONTEXT = { NO_MEMORY };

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

bool AppHost::open(const AppDescription &app)
{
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
    instance_ = app_->create(CONTEXT);
    if (!instance_.screen) throw std::bad_alloc();
    instance_.screen->build(root);
}

void AppHost::close()
{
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
    if (instance_.theme) tell_app([&] { instance_.theme->theme_changed(); });
}

void AppHost::screen_off()
{
    if (instance_.power) tell_app([&] { instance_.power->screen_off(); });
}

void AppHost::screen_on()
{
    if (instance_.power) tell_app([&] { instance_.power->screen_on(); });
}

void AppHost::destroy_app()
{
    std::unique_ptr<AppScreen> screen = std::move(instance_.screen);
    instance_ = AppInstance();          /* nobody calls into it from here on */
    call_app([&] { screen.reset(); });
    close_when_returned_ = false;       /* it is closing already */
    app_ = nullptr;
    if (page_) {
        lv_obj_t *page = page_;
        page_ = nullptr;
        ui_destroy_app_page(page);
    }
}

void AppHost::leave()
{
    destroy_app();
    stage_.give_back_resources();
    stage_.show_launcher();
}

void AppHost::fail()
{
    const AppDescription &app = *app_;
    close_when_returned_ = false;
    destroy_app();
    stage_.clear_area();
    leave();
    stage_.say_app_stopped(app);
}
