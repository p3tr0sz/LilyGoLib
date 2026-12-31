/**
 * @file  staged_watch.h
 * @brief AppHost on the stage of the firmware (shell/watch_stage.h), with a launcher and an app of real widgets, and
 *        everything the stage asks the board for in one list.
 */
#pragma once

#include "core/app/tests/app_fixture.h"
#include "core/app/tests/fake_heap.h"
#include "core/lifecycle/open_app_lease.h"
#include "shell/app_host.h"
#include "shell/watch_stage.h"
#include "ui_kit/feedback.h"
#include "ui_kit/key_holder.h"
#include "ui_kit/tests/lvgl/lvgl_memory.h"
#include "ui_kit/tests/lvgl/quiet_platform.h"
#include "ui_kit/tests/lvgl/scripted_screen.h"

#include <functional>
#include <string>
#include <vector>

typedef std::vector<std::string> Asked;
inline Asked s_asked;
inline bool s_is_stage_on_ui_thread = true, s_is_stage_dark = false, s_is_button_awaited = false;
inline lv_group_t *s_launcher_keys = nullptr;

inline void ask(const std::string &what) { s_asked.push_back(what); }

struct SampleScript {
    std::function<void(lv_obj_t *page)> on_build = [](lv_obj_t *) {};
    std::function<void()> on_end = [] {};
};
inline SampleScript s_sample;
inline AppCloser *s_sample_closer = nullptr;

class StagedApp final : public AppScreen {
public:
    ~StagedApp() override
    {
        ask("end");
        s_sample.on_end();
    }
    void build(lv_obj_t *page) override
    {
        ask("build");
        lv_label_set_text(lv_label_create(page), "app");
        s_sample.on_build(page);
    }
};

inline AppInstance create_staged(const AppContext &context)
{
    s_sample_closer = &context.closer;
    AppInstance instance;
    instance.screen = std::make_unique<StagedApp>();
    return instance;
}

/* A part of the watch that an app needs. */
inline bool s_is_part_busy = false;
inline const app_resource_t SAMPLE_PART = { "Part",
    [](const app_resource_t *, resource_error_t *error) {
        if (s_is_part_busy) resource_error_set(error, "It is busy.");
        else ask("part taken");
        return !s_is_part_busy;
    },
    [](const app_resource_t *) { ask("part back"); }, nullptr };
inline const app_resource_t *const SAMPLE_PARTS[] = { &SAMPLE_PART, nullptr };

inline AppDescription staged_app(const char *id = "sample", const char *name = "Sample")
{
    AppDescription app = fixture_app(id, name);
    app.create = create_staged;
    app.resources = SAMPLE_PARTS;
    return app;
}

inline const WatchStageParts NOTED_PARTS = {
    [] { return s_is_stage_on_ui_thread; },
    [] { return s_is_stage_dark; },
    [] { return s_is_button_awaited; },
    [](AppButton button, ButtonPress) { ask(button == AppButton::Boot ? "Boot left over" : "Power left over"); },
    [](lv_dir_t from) { ask(from == LV_DIR_LEFT ? "wipe from the left" : from == LV_DIR_RIGHT ? "wipe from the right" : "wipe?"); },
    [](const char *id) { ask(std::string("note ") + (id ? id : "none")); },
    [](AppCategory category) { ask(std::string("accent of ") + app_category_name(category)); },
    [] { ask("accent off"); },
    [] { ask("launcher shows"); },
    [] { ask(lv_group_get_default() == s_launcher_keys ? "launcher returns" : "launcher returns without its keys"); },
    [](const char *app, const char *reason) { ask(std::string("refused ") + app + ": " + reason); },
    [](const char *app) { ask(std::string("stopped ") + app); },
};

/* The shell as setupGui() leaves it, with nothing open. */
class StagedWatch {
public:
    StagedWatch()
    {
        s_sample = SampleScript();
        s_is_stage_on_ui_thread = true;
        s_is_stage_dark = s_is_button_awaited = s_is_part_busy = false;
        s_launcher_keys = launcher_keys;
        ui_set_feedback([](Feedback kind) { ask(kind == Feedback::Tap ? "tap felt" : "something else felt"); });
        lv_group_add_obj(launcher_keys, icon);
        ui_set_default_group(launcher_keys);
        stage.start(launcher_screen());
        screen.run(50);
        start_anew();
    }
    ~StagedWatch()
    {
        host.close_old_app();
        s_sample = SampleScript();
        ui_set_feedback(nullptr);
        lv_obj_delete(tiles);
        lv_timer_delete(idle_timer);
        lv_timer_delete(status_timer);
        ui_set_default_group(screen.group);
        lv_group_set_default(nullptr);
        lv_group_delete(launcher_keys);
        lv_group_delete(app_keys);
    }
    StagedWatch(const StagedWatch &) = delete;
    StagedWatch &operator=(const StagedWatch &) = delete;

    void start_anew()
    {
        s_asked.clear();
        log_of_test().clear();
    }

    LauncherScreen launcher_screen() const { return { tiles, launcher_keys, app_keys, { idle_timer, status_timer } }; }
    bool is_app_in_front() const { return lv_tileview_get_tile_active(tiles) == app_tile; }
    bool has_keys(lv_group_t *group) const
    {
        return lv_group_get_default() == group && lv_indev_get_group(screen.encoder.device) == group;
    }
    bool do_timers_rest() const { return lv_timer_get_paused(idle_timer) && lv_timer_get_paused(status_timer); }
    bool do_timers_run() const { return !lv_timer_get_paused(idle_timer) && !lv_timer_get_paused(status_timer); }

    ScriptedScreen &screen = ScriptedScreen::get();
    lv_obj_t *tiles = lv_tileview_create(lv_screen_active());
    lv_obj_t *launcher_tile = lv_tileview_add_tile(tiles, 0, 0, LV_DIR_HOR);
    lv_obj_t *app_tile = lv_tileview_add_tile(tiles, 0, 1, LV_DIR_HOR);
    lv_obj_t *icon = lv_button_create(launcher_tile);
    lv_group_t *launcher_keys = lv_group_create(), *app_keys = lv_group_create();
    lv_timer_t *idle_timer = lv_timer_create([](lv_timer_t *) {}, 200, nullptr);
    lv_timer_t *status_timer = lv_timer_create([](lv_timer_t *) {}, 10000, nullptr);
    FakeHeap heap;
    WatchStage stage{ NOTED_PARTS };
    AppHost host{ stage, heap, NO_APPS };
    const AppDescription app = staged_app();
};
