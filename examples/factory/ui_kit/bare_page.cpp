/* Built like the titled page (a root that holds a back button and the content), so everything that takes a
 * page works with both: ui_destroy_app_page(), ui_push_page(), the back swipe. */
#include "page.h"

#include <lvgl.h>

static lv_obj_t *full_size(lv_obj_t *parent)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_set_size(box, LV_PCT(100), LV_PCT(100));
    /* What sticks out would let it scroll sideways, and that takes the back swipe away. */
    lv_obj_remove_flag(box, LV_OBJ_FLAG_SCROLLABLE);
    return box;
}

/* Only an encoder ever gets to it, and only then it shows. Where there is touch it stays hidden. */
static lv_obj_t *back_button(lv_obj_t *page, lv_event_cb_t back_cb)
{
    lv_obj_t *button = lv_button_create(page);
    lv_obj_align(button, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_set_style_opa(button, LV_OPA_TRANSP, 0);
    lv_obj_set_style_opa(button, LV_OPA_COVER, LV_STATE_FOCUSED);
    lv_label_set_text(lv_label_create(button), LV_SYMBOL_LEFT);
    lv_obj_add_event_cb(button, back_cb, LV_EVENT_CLICKED, nullptr);
    return button;
}

lv_obj_t *ui_create_bare_page(lv_obj_t *parent, lv_event_cb_t back_cb)
{
    lv_obj_t *page = full_size(parent);
    lv_obj_set_style_bg_color(page, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(page, LV_OPA_COVER, 0);
    lv_obj_t *back = back_button(page, back_cb);
    lv_obj_t *content = full_size(page);
    lv_obj_set_user_data(content, page);
    lv_obj_move_foreground(back);
    ui_enable_page_back(page, back);
    return content;
}
