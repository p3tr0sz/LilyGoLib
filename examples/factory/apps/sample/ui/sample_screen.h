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

/* The buffers the app declares. */
struct SampleMemory {
    static constexpr size_t READINGS = 4 * 1024;
    static constexpr int32_t PICTURE_SIDE = 128;
    static constexpr size_t PICTURE_BYTES = PICTURE_SIDE * PICTURE_SIDE * sizeof(lv_color32_t);

    uint8_t *readings;
    uint8_t *filter;
    void *picture;
};

class SampleScreen final : public AppScreen, public BackHandler, public SampleControls {
public:
    SampleScreen(AppCloser &closer, SampleProbe &probe, const SampleMemory &memory)
        : closer_(closer), probe_(probe), memory_(memory) {}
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
    void show_picture();
    void take_reading();
    static void field_left_cb(lv_event_t *event);
    static void close_cb(lv_event_t *event);
    static void refresh_cb(lv_timer_t *timer);

    struct TimerDeleter {
        void operator()(lv_timer_t *timer) const { lv_timer_delete(timer); }
    };

    AppCloser &closer_;
    SampleProbe &probe_;
    const SampleMemory memory_;
    size_t taken_ = 0;                          /* readings so far */
    lv_obj_t *page_ = nullptr;                  /* the shell deletes the page, with everything on it */
    lv_obj_t *status_ = nullptr;
    lv_obj_t *picture_ = nullptr;               /* a canvas on memory_.picture */
    lv_obj_t *close_button_ = nullptr;
    lv_obj_t *field_ = nullptr;
    bool is_in_mode_ = true;                    /* as if a mode were open: the first back leaves it */
    BackgroundWork work_{ std::chrono::milliseconds(500) };
    std::unique_ptr<lv_timer_t, TimerDeleter> refresh_;     /* last, so it goes before what it reads */
};
