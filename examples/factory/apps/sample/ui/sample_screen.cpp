#include "sample_screen.h"

#include "ui_kit/page.h"

#if defined(ARDUINO_T_WATCH_S3_ULTRA) && !defined(ARDUINO)

static constexpr std::chrono::hours UNTIL_STOPPED(24);
static constexpr uint32_t REFRESH_MS = 50;

static SampleScreen *s_open = nullptr;

SampleScreen *SampleScreen::open_one()
{
    return s_open;
}

SampleScreen::~SampleScreen()
{
    s_open = nullptr;
    closer_.close();            /* only to show that asking now does nothing */
    note_("destroyed");
}

void SampleScreen::build(lv_obj_t *root)
{
    s_open = this;
    page_ = root;
    note_("build");
    /* The page outlives this object, so its callback gets the function, not `this`. */
    lv_obj_add_event_cb(root, [](lv_event_t *event) {
        reinterpret_cast<Note>(lv_event_get_user_data(event))("page gone");
    }, LV_EVENT_DELETE, reinterpret_cast<void *>(note_));
    status_ = lv_label_create(root);
    lv_label_set_text(status_, work_state());
    close_button_ = lv_button_create(root);
    lv_obj_add_event_cb(close_button_, close_cb, LV_EVENT_CLICKED, this);
    refresh_.reset(lv_timer_create(refresh_cb, REFRESH_MS, this));
}

bool SampleScreen::handle_back()
{
    note_(is_in_mode_ ? "back handled" : "back");
    const bool was_in_mode = is_in_mode_;
    is_in_mode_ = false;
    return was_in_mode;
}

/* Asked twice on purpose; the second changes nothing. */
void SampleScreen::close_cb(lv_event_t *event)
{
    SampleScreen &self = *static_cast<SampleScreen *>(lv_event_get_user_data(event));
    self.closer_.close();
    self.closer_.close();
    if (s_open == &self) self.note_("callback done");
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
