#include "sample_screen.h"

#include "ui_kit/labels.h"
#include "ui_kit/made.h"

#if defined(ARDUINO_T_WATCH_S3_ULTRA) && !defined(ARDUINO)

static constexpr std::chrono::hours UNTIL_STOPPED(24);
static constexpr uint32_t REFRESH_MS = 50;

/* Its widgets and its buffers are still there. */
SampleScreen::~SampleScreen()
{
    if (picture_) take_reading();
    probe_.destroyed();
}

/* Stops at the first part there is no memory for; the shell then destroys what there is. */
void SampleScreen::build(lv_obj_t *root)
{
    page_ = root;
    lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
    probe_.building(*this);
    status_ = ui_made(lv_label_create(root));
    lv_label_set_text(status_, work_state());
    close_button_ = ui_made(lv_button_create(root));
    lv_obj_add_event_cb(close_button_, close_cb, LV_EVENT_CLICKED, this);
    field_ = ui_made(lv_textarea_create(root));
    lv_textarea_set_one_line(field_, true);
    lv_obj_add_event_cb(field_, field_left_cb, LV_EVENT_DEFOCUSED, this);
    show_picture();
    refresh_ = ui_start_timer(refresh_cb, REFRESH_MS, this);
}

/* The canvas points into the buffer until the shell deletes the page, which it does before it frees the buffer. */
void SampleScreen::show_picture()
{
    if (memory_.readings[0] || memory_.filter[0]) probe_.note("memory not zeroed");
    picture_ = ui_made(lv_canvas_create(page_));
    lv_canvas_set_buffer(picture_, memory_.picture, SampleMemory::PICTURE_SIDE, SampleMemory::PICTURE_SIDE,
                         LV_COLOR_FORMAT_ARGB8888);
    take_reading();
}

/* Made up; it writes to every buffer, as real work would. */
void SampleScreen::take_reading()
{
    const size_t at = taken_++ % SampleMemory::READINGS;
    memory_.readings[at] = 1;
    memory_.filter[at] = memory_.readings[at];
    lv_canvas_set_px(picture_, (int32_t)(at % SampleMemory::PICTURE_SIDE), (int32_t)(at / SampleMemory::PICTURE_SIDE),
                     lv_color_white(), LV_OPA_COVER);
}

/* Also when the app is closed while the field has the focus: the shell takes it away before it destroys the
 * app, so `this` is still there. */
void SampleScreen::field_left_cb(lv_event_t *event)
{
    static_cast<SampleScreen *>(lv_event_get_user_data(event))->probe_.note("field left");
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
    SampleScreen &self = *static_cast<SampleScreen *>(lv_timer_get_user_data(timer));
    ui_label_set_text_if_changed(self.status_, self.work_state());
    self.take_reading();
}

void SampleScreen::push_page()
{
    sub_page_.open(page_, "Sample page", [](lv_obj_t *content) { ui_made(ui_create_caption(content, "Go back")); });
}

void SampleScreen::enter_field()
{
    lv_group_focus_obj(field_);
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
