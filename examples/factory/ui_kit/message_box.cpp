#include "message_box.h"

#include "key_holder.h"
#include "labels.h"
#include "message_view.h"
#include "on_top.h"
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
    notice_use();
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
    if (!box_) return;
    ui_label_set_text_if_changed(ui_message_text(box_), text);
    used_at_ms_ = lv_tick_get();
}

bool MessageBox::is_on_top() const
{
    if (!box_) return false;
    lv_obj_update_layout(box_);
    lv_area_t area;
    lv_obj_get_coords(box_, &area);
    return ui_is_on_top_at(box_, { (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2 });
}

/* Its parts keep their events for themselves. The encoder only moves the focus. */
void MessageBox::notice_use()
{
    used_at_ms_ = lv_tick_get();
    lv_obj_tree_walk(box_, [](lv_obj_t *part, void *self) {
        for (const lv_event_code_t code : { LV_EVENT_PRESSED, LV_EVENT_FOCUSED }) lv_obj_add_event_cb(part, used_cb, code, self);
        return LV_OBJ_TREE_WALK_NEXT;
    }, this);
}

void MessageBox::used_cb(lv_event_t *event)
{
    static_cast<MessageBox *>(lv_event_get_user_data(event))->used_at_ms_ = lv_tick_get();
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
