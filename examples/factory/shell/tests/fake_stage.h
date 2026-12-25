/**
 * @file  fake_stage.h
 * @brief A watch without a screen: it writes down what AppHost asks for, in order.
 */
#pragma once

#include "shell/app_stage.h"
#include "ui_kit/page.h"

#include <string>
#include <vector>

typedef std::vector<std::string> Trace;

/* One trace for the stage, the pages and the app, because the order between them is what counts. */
Trace &trace();
size_t times_traced(const char *entry);
void press_back();              /* on the page made last, as LVGL would, even if it is gone */

class FakeStage final : public AppStage {
public:
    FakeStage() { trace().clear(); }

    lv_obj_t *area() override;
    bool take_resources(const AppDescription &app) override;
    void before_build(const AppDescription &app) override;
    void show_app() override { trace().push_back("shown"); }
    void give_back_resources() override { trace().push_back("resources back"); }
    void show_launcher() override { trace().push_back("launcher"); }
    void clear_area() override { trace().push_back("area cleared"); }
    void say_app_stopped(const AppDescription &app) override;

    bool is_locked = false;
    bool refuses = false;
};
