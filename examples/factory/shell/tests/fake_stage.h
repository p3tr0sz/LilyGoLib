/**
 * @file  fake_stage.h
 * @brief A watch without a screen: it writes down what AppHost asks for, in order.
 */
#pragma once

#include "shell/app_stage.h"
#include "ui_kit/page.h"

#include <functional>
#include <string>
#include <utility>
#include <vector>

typedef std::vector<std::string> Trace;

/* One trace for the stage, the pages and the app, because the order between them is what counts. */
Trace &trace();
size_t times_traced(const char *entry);
void press_back();              /* on the page made last, as LVGL would, even if it is gone */
extern std::function<void()> s_while_releasing;     /* the app's callbacks that LVGL calls then */

class FakeStage final : public AppStage {
public:
    FakeStage()
    {
        trace().clear();
        s_while_releasing = [] {};
    }

    bool is_ui_thread() override { return !is_other_thread; }
    bool is_dark() override { return is_display_dark; }
    bool are_buttons_taken() override { return is_app_covered; }
    bool is_locked() override { return is_clock_page_seen; }
    void button_left_over(AppButton button, ButtonPress press) override { left_over.push_back({ button, press }); }
    void log_refused(const char *call, const char *reason) override
    {
        trace().push_back(std::string(call) + " refused: " + reason);
    }
    bool run_soon(void (*job)(void *), void *user_data) override;
    void run_jobs();            /* what LVGL does once the callback that runs now has returned */

    lv_obj_t *area() override;
    bool take_resources(const AppDescription &app) override;
    void say_refused(const AppDescription &app, const char *reason) override;
    void before_build(const AppDescription &app) override;
    void show_app() override { trace().push_back("shown"); }
    void give_back_resources() override
    {
        trace().push_back("resources back");
        on_give_back();
    }
    void show_launcher() override { trace().push_back("launcher"); }
    void log_slow_closing(const AppDescription &app, uint32_t total_ms, uint32_t app_ms) override
    {
        trace().push_back(std::string(app.name) + " closed in " + std::to_string(total_ms) + ", " + std::to_string(app_ms));
    }
    void clear_area() override { trace().push_back("area cleared"); }
    void say_app_stopped(const AppDescription &app) override;

    bool is_screen_locked = false;
    bool refuses = false;
    std::function<void()> on_resources = [] {};         /* what taking them changes */
    std::function<void()> on_give_back = [] {};
    std::function<void()> on_lvgl_memory = [] {};       /* a request or a message, which take some on the watch */
    bool is_other_thread = false;
    bool is_display_dark = false;
    bool is_app_covered = false;
    bool has_no_memory = false;
    bool is_clock_page_seen = false;
    std::vector<std::pair<AppButton, ButtonPress>> left_over;       /* the presses that no app wanted */

private:
    std::vector<std::function<void()>> jobs_;
};
