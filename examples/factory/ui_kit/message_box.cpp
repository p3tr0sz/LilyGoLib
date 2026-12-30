#include "message_box.h"

#include "key_holder.h"
#include "labels.h"
#include "message_view.h"
#include "try_build.h"

#include <utility>

MessageBox::MessageBox(std::function<void(size_t button)> answered)
    : answered_(std::make_shared<const std::function<void(size_t)>>(std::move(answered))) {}

bool MessageBox::open(const char *title, const char *text, std::initializer_list<const char *> buttons, MessageStyle style)
{
    const bool is_shown = show(title, text, buttons, style);
    KeyHolder::end_held_press();            /* last: it may destroy this */
    return is_shown;
}

bool MessageBox::show(const char *title, const char *text, std::initializer_list<const char *> buttons, MessageStyle style)
{
    try {
        lv_obj_t *const box = ui_show_message(title, text, buttons.begin(), buttons.size(), style);
        close();
        box_ = box;
    } catch (...) {
        ui_say_no_memory();
        return false;
    }
    lv_obj_add_event_cb(box_, gone_cb, LV_EVENT_DELETE, this);
    for (size_t i = 0; i < buttons.size(); i++) {
        lv_obj_add_event_cb(ui_message_button(box_, i), answered_cb, LV_EVENT_CLICKED, this);
    }
    return true;
}

void MessageBox::close()
{
    if (box_) lv_msgbox_close(box_);        /* gone_cb() clears it */
}

void MessageBox::change_text(const char *text)
{
    if (box_) ui_label_set_text_if_changed(ui_message_text(box_), text);
}

void MessageBox::gone_cb(lv_event_t *event)
{
    static_cast<MessageBox *>(lv_event_get_user_data(event))->box_ = nullptr;
}

void MessageBox::answered_cb(lv_event_t *event)
{
    MessageBox *const self = static_cast<MessageBox *>(lv_event_get_user_data(event));
    const Listener answered = self->answered_;
    const size_t button = lv_obj_get_index(lv_event_get_current_target_obj(event));
    self->close();
    if (!answered || !*answered) return;
    try {
        (*answered)(button);
    } catch (...) {
        ui_say_no_memory();
    }
}
