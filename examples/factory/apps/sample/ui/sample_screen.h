/**
 * @file  sample_screen.h
 * @brief The one screen of the sample app.
 */
#pragma once

#include "apps/sample/application/background_work.h"
#include "apps/sample/application/sample_probe.h"
#include "core/app/app_closer.h"
#include "core/app/app_instance.h"

#include <lvgl.h>

class SampleScreen final : public AppScreen, public BackHandler, public SampleControls {
public:
    SampleScreen(AppCloser &closer, SampleProbe &probe) : closer_(closer), probe_(probe) {}
    ~SampleScreen() override;

    void build(lv_obj_t *root) override;
    bool handle_back() override;

    void push_page() override;
    void enter_field() override;
    void start_work() override;
    void start_failing_work() override;
    void tap_close() override;
    const char *work_state() const override;

private:
    static void field_left_cb(lv_event_t *event);
    static void close_cb(lv_event_t *event);
    static void refresh_cb(lv_timer_t *timer);

    struct TimerDeleter {
        void operator()(lv_timer_t *timer) const { lv_timer_delete(timer); }
    };

    AppCloser &closer_;
    SampleProbe &probe_;
    lv_obj_t *page_ = nullptr;                  /* the shell deletes the page, with everything on it */
    lv_obj_t *status_ = nullptr;
    lv_obj_t *close_button_ = nullptr;
    lv_obj_t *field_ = nullptr;
    bool is_in_mode_ = true;                    /* as if a mode were open: the first back leaves it */
    BackgroundWork work_{ std::chrono::milliseconds(500) };
    std::unique_ptr<lv_timer_t, TimerDeleter> refresh_;     /* last, so it goes before what it reads */
};
