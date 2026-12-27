#if defined(LVGL_HOST_TEST)
#include "plain_page.h"

#include "scripted_screen.h"      /* brings LVGL */
#include "ui_kit/message_view.h"
#include "ui_kit/page_slide.h"

lv_obj_t *s_back_button = nullptr;
bool s_has_touch = true;
bool s_pages_move = false;

static lv_obj_t *full_size(lv_obj_t *parent)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_set_size(box, LV_PCT(100), LV_PCT(100));
    return box;
}

lv_obj_t *ui_create_app_page(lv_obj_t *parent, const char *title, lv_event_cb_t back_cb)
{
    lv_obj_t *page = full_size(parent);
    lv_obj_t *bar = lv_obj_create(page);
    lv_obj_t *back = lv_button_create(bar);
    lv_obj_add_event_cb(back, back_cb, LV_EVENT_CLICKED, nullptr);
    lv_label_set_text(lv_label_create(bar), title);
    lv_obj_t *content = full_size(page);
    /* A sub-page has the column of the real page, so that a finger finds every widget. The tests of the app host put
     * their widgets on the first page by hand. */
    if (ui_page_of(parent)) lv_obj_set_flex_flow(content, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_user_data(content, page);
    ui_enable_page_back(page, back);
    return content;
}

void ui_enable_page_back(lv_obj_t *, lv_obj_t *back)
{
    s_back_button = back;
    if (s_has_touch) lv_obj_add_flag(back, LV_OBJ_FLAG_HIDDEN);
}

bool ui_swipe_back_is_moving(lv_obj_t *) { return s_pages_move; }

void ui_enable_message_back(lv_obj_t *, lv_obj_t *button) { s_back_button = button; }

void ui_destroy_app_page(lv_obj_t *content)
{
    if (lv_group_t *group = lv_group_get_default()) {
        lv_group_remove_all_objs(group);
        lv_group_set_editing(group, false);
    }
    lv_obj_delete(static_cast<lv_obj_t *>(lv_obj_get_user_data(content)));
}
#endif /* LVGL_HOST_TEST */
