#include "page_move.h"

lv_event_code_t ui_page_leaves_place_event()
{
    static const lv_event_code_t code = static_cast<lv_event_code_t>(lv_event_register_id());
    return code;
}

lv_event_code_t ui_page_is_in_place_event()
{
    static const lv_event_code_t code = static_cast<lv_event_code_t>(lv_event_register_id());
    return code;
}

/* The page is asked, with a bool for the answer. */
static lv_event_code_t question_event()
{
    static const lv_event_code_t code = static_cast<lv_event_code_t>(lv_event_register_id());
    return code;
}

void ui_back_stays_in_app_when(lv_obj_t *content, bool (*stays)())
{
    lv_obj_t *const page = content ? static_cast<lv_obj_t *>(lv_obj_get_user_data(content)) : nullptr;
    if (!page) return;
    lv_obj_add_event_cb(page, [](lv_event_t *question) {
        const auto stays_now = reinterpret_cast<bool (*)()>(lv_event_get_user_data(question));
        if (stays_now()) *static_cast<bool *>(lv_event_get_param(question)) = true;
    }, question_event(), reinterpret_cast<void *>(stays));
}

bool ui_does_back_stay_in_app(lv_obj_t *page)
{
    bool stays = false;
    lv_obj_send_event(page, question_event(), &stays);
    return stays;
}
