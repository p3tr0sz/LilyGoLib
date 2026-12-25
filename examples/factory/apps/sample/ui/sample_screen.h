/**
 * @file  sample_screen.h
 * @brief The one screen of the sample app.
 */
#pragma once

#include "apps/sample/application/background_work.h"
#include "core/app/app_closer.h"
#include "core/app/app_instance.h"

#include <lvgl.h>

class SampleScreen final : public AppScreen, public BackHandler {
public:
    typedef void (*Note)(const char *what);     /* told what happens, for the tests */

    SampleScreen(AppCloser &closer, Note note) : closer_(closer), note_(note) {}
    ~SampleScreen() override;

    void build(lv_obj_t *root) override;
    bool handle_back() override;

    /* What a person would do; the tests do it through these. */
    void push_page();
    void start_work();
    void start_failing_work();
    void tap_close();
    const char *work_state() const;             /* "idle", "busy", "done" or "failed" */

    static SampleScreen *open_one();            /* nullptr when the app is closed */

private:
    static void close_cb(lv_event_t *event);
    static void refresh_cb(lv_timer_t *timer);

    struct TimerDeleter {
        void operator()(lv_timer_t *timer) const { lv_timer_delete(timer); }
    };

    AppCloser &closer_;
    const Note note_;
    lv_obj_t *page_ = nullptr;                  /* the shell deletes the page, with everything on it */
    lv_obj_t *status_ = nullptr;
    lv_obj_t *close_button_ = nullptr;
    bool is_in_mode_ = true;                    /* as if a mode were open: the first back leaves it */
    BackgroundWork work_{ std::chrono::milliseconds(500) };
    std::unique_ptr<lv_timer_t, TimerDeleter> refresh_;     /* last, so it goes before what it reads */
};
