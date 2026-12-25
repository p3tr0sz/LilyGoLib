#include "listener.h"

void Listener::start(lv_obj_t *object, lv_event_code_t code, lv_event_cb_t callback, void *user_data)
{
    stop();
    lv_obj_add_event_cb(object, callback, code, user_data);
    object_ = object;
    callback_ = callback;
    user_data_ = user_data;
}

void Listener::stop()
{
    if (!object_) return;
    lv_obj_remove_event_cb_with_user_data(object_, callback_, user_data_);
    object_ = nullptr;
}
