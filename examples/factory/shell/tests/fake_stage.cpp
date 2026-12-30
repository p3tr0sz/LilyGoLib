#if defined(LIFECYCLE_HOST_TEST)
#include "fake_stage.h"

struct _lv_obj_t {
    int unused;
};

static lv_obj_t s_area;
static lv_obj_t s_page;
static lv_event_cb_t s_back = nullptr;
std::function<void()> s_while_releasing;

Trace &trace()
{
    static Trace entries;
    return entries;
}

size_t times_traced(const char *entry)
{
    size_t times = 0;
    for (const std::string &traced : trace()) times += traced == entry ? 1 : 0;
    return times;
}

void press_back()
{
    s_back(nullptr);
}

lv_obj_t *ui_create_app_page(lv_obj_t *, const char *title, lv_event_cb_t back_cb)
{
    trace().push_back(std::string("page ") + title);
    s_back = back_cb;
    return &s_page;
}

lv_obj_t *ui_create_bare_page(lv_obj_t *, lv_event_cb_t back_cb)
{
    trace().push_back("bare page");
    s_back = back_cb;
    return &s_page;
}

void ui_release_app_page(lv_obj_t *page)
{
    trace().push_back(page == &s_page ? "page released" : "something else released");
    s_while_releasing();
}

void ui_destroy_app_page(lv_obj_t *page)
{
    trace().push_back(page == &s_page ? "page gone" : "something else gone");
}

bool FakeStage::run_soon(void (*job)(void *), void *user_data)
{
    on_lvgl_memory();
    if (!has_no_memory) jobs_.push_back([=] { job(user_data); });
    return !has_no_memory;
}

void FakeStage::run_jobs()
{
    const std::vector<std::function<void()>> jobs = std::move(jobs_);
    jobs_.clear();
    for (const auto &job : jobs) job();
}

lv_obj_t *FakeStage::area()
{
    return is_screen_locked ? nullptr : &s_area;
}

bool FakeStage::take_resources(const AppDescription &app)
{
    trace().push_back(std::string(refuses ? "refused " : "resources for ") + app.id);
    on_resources();
    return !refuses;
}

void FakeStage::say_refused(const AppDescription &app, const char *reason)
{
    on_lvgl_memory();
    trace().push_back(std::string("refused ") + app.name + ": " + reason);
}

void FakeStage::before_build(const AppDescription &app)
{
    trace().push_back(std::string("before ") + app.id);
}

void FakeStage::say_app_stopped(const AppDescription &app)
{
    trace().push_back(std::string("stopped ") + app.name);
}
#endif
