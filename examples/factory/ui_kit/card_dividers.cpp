/* The lines between the rows of a card: ui_create_card_item() puts one under each row and marks it. */
#include "card_dividers.h"

#include "cards.h"

void ui_card_row_set_hidden(lv_obj_t *row, bool hidden)
{
    if (!row) return;
    if (hidden) lv_obj_add_flag(row, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_remove_flag(row, LV_OBJ_FLAG_HIDDEN);

    /* A divider shows only between two visible rows. Dividers this function
     * hides carry USER_1; others that are hidden (under pills) stay hidden. */
    lv_obj_t *card = lv_obj_get_parent(row);
    uint32_t count = lv_obj_get_child_count(card);
    for (uint32_t i = 0; i < count; i++) {
        lv_obj_t *div = lv_obj_get_child(card, i);
        if (!lv_obj_has_flag(div, LV_OBJ_FLAG_USER_2)) continue;
        bool ours = lv_obj_has_flag(div, LV_OBJ_FLAG_USER_1);
        if (lv_obj_has_flag(div, LV_OBJ_FLAG_HIDDEN) && !ours) continue;
        lv_obj_t *prev = i > 0 ? lv_obj_get_child(card, i - 1) : NULL;
        bool show = prev && !lv_obj_has_flag(prev, LV_OBJ_FLAG_HIDDEN);
        bool row_after = false;
        for (uint32_t k = i + 1; k < count && show; k++) {
            lv_obj_t *next = lv_obj_get_child(card, k);
            if (!lv_obj_has_flag(next, LV_OBJ_FLAG_USER_2) && !lv_obj_has_flag(next, LV_OBJ_FLAG_HIDDEN)) {
                row_after = true;
                break;
            }
        }
        show = show && row_after;
        if (show) lv_obj_remove_flag(div, (lv_obj_flag_t)(LV_OBJ_FLAG_HIDDEN | LV_OBJ_FLAG_USER_1));
        else lv_obj_add_flag(div, (lv_obj_flag_t)(LV_OBJ_FLAG_HIDDEN | LV_OBJ_FLAG_USER_1));
    }
}

void ui_card_row_without_divider(lv_obj_t *row)
{
    lv_obj_t *divider = lv_obj_get_sibling(row, 1);
    if (!divider || !lv_obj_has_flag(divider, LV_OBJ_FLAG_USER_2)) return;
    lv_obj_add_flag(divider, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(divider, LV_OBJ_FLAG_USER_3);        /* or it would show when a row follows */
}
