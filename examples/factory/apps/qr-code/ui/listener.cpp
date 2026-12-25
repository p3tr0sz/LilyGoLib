#include "listener.h"

void Listener::start(lv_obj_t *object, std::initializer_list<lv_event_code_t> codes, lv_event_cb_t callback, void *user_data)
{
    stop();
    object_ = object;
    callback_ = callback;
    user_data_ = user_data;
    for (const lv_event_code_t code : codes) lv_obj_add_event_cb(object, callback, code, user_data);
}

void Listener::stop()
{
    if (!object_) return;
    lv_obj_remove_event_cb_with_user_data(object_, callback_, user_data_);
    object_ = nullptr;
}
