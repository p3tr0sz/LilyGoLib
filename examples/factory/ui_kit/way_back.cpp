/* Every way back a board has, for a page and for a message. */
#include "back_key.h"
#include "back_swipe.h"
#include "board_input.h"
#include "message_view.h"
#include "page.h"
#include "screen_size.h"

void ui_enable_page_back(lv_obj_t *page, lv_obj_t *back_btn)
{
    if (ui_board_input().has_touch) lv_obj_add_flag(back_btn, LV_OBJ_FLAG_HIDDEN);
    ui_enable_edge_swipe_back(page, back_btn);
    ui_add_back_key(page, back_btn);
}

/* No swipe on a small screen: it has a button for it. */
void ui_enable_message_back(lv_obj_t *box, lv_obj_t *button)
{
    ui_add_message_back_key(box, button);
    if (!ui_is_small_screen()) ui_enable_edge_swipe_back(box, button);
}
