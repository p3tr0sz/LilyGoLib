#include "sample_screen.h"

#include "ui_kit/made.h"
#include "ui_kit/page.h"

#if defined(ARDUINO_T_WATCH_S3_ULTRA) && !defined(ARDUINO)

static constexpr std::chrono::hours UNTIL_STOPPED(24);
static constexpr uint32_t REFRESH_MS = 50;

SampleScreen::~SampleScreen()
{
    probe_.destroyed();
}

/* Stops at the first part there is no memory for; the shell then destroys what there is. */
void SampleScreen::build(lv_obj_t *root)
{
    page_ = root;
    /* The page outlives this object, so its callback gets the probe, not `this`. */
    lv_obj_add_event_cb(root, page_gone_cb, LV_EVENT_DELETE, &probe_);
    probe_.building(*this);
    status_ = ui_made(lv_label_create(root));
    lv_label_set_text(status_, work_state());
    close_button_ = ui_made(lv_button_create(root));
    lv_obj_add_event_cb(close_button_, close_cb, LV_EVENT_CLICKED, this);
    refresh_.reset(ui_made(lv_timer_create(refresh_cb, REFRESH_MS, this)));
}

void SampleScreen::page_gone_cb(lv_event_t *event)
{
    static_cast<SampleProbe *>(lv_event_get_user_data(event))->note("page gone");
}

bool SampleScreen::handle_back()
{
    probe_.note(is_in_mode_ ? "back handled" : "back");
    const bool was_in_mode = is_in_mode_;
    is_in_mode_ = false;
    return was_in_mode;
}

void SampleScreen::close_cb(lv_event_t *event)
{
    SampleScreen &self = *static_cast<SampleScreen *>(lv_event_get_user_data(event));
    self.closer_.close();       /* the app goes once this callback has returned, not before */
    self.probe_.note("callback done");
}

/* The thread never touches LVGL: the screen comes and looks. */
void SampleScreen::refresh_cb(lv_timer_t *timer)
{
    const SampleScreen &self = *static_cast<SampleScreen *>(lv_timer_get_user_data(timer));
    lv_label_set_text(self.status_, self.work_state());
}

void SampleScreen::push_page()
{
    ui_push_page(page_, "Sample page");
}

void SampleScreen::start_work()
{
    work_.start([](BackgroundWork::StopSign &stop) { return stop.wait_for(UNTIL_STOPPED); });
}

void SampleScreen::start_failing_work()
{
    work_.start([](BackgroundWork::StopSign &) { return false; });
}

void SampleScreen::tap_close()
{
    lv_obj_send_event(close_button_, LV_EVENT_CLICKED, NULL);
}

const char *SampleScreen::work_state() const
{
    switch (work_.state()) {
    case BackgroundWork::State::Idle:   return "idle";
    case BackgroundWork::State::Busy:   return "busy";
    case BackgroundWork::State::Done:   return "done";
    case BackgroundWork::State::Failed: return "failed";
    }
    return "";
}

#endif
