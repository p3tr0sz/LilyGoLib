#include "card_dividers.h"

#include "cards.h"
#include "screen_size.h"
#include "theme.h"

/* USER_2: a line. USER_3: hidden because no row follows. USER_1: hidden with a row. */
static constexpr lv_obj_flag_t IS_LINE = LV_OBJ_FLAG_USER_2;
static constexpr lv_obj_flag_t HIDDEN_AS_LAST = static_cast<lv_obj_flag_t>(LV_OBJ_FLAG_HIDDEN | LV_OBJ_FLAG_USER_3);

/* The row that is there now was the last one until now. */
static void show_the_last_line(lv_obj_t *card)
{
    for (int32_t i = static_cast<int32_t>(lv_obj_get_child_count(card)) - 1; i >= 0; i--) {
        lv_obj_t *const line = lv_obj_get_child(card, i);
        if (!lv_obj_has_flag(line, IS_LINE)) continue;
        if (lv_obj_has_flag(line, LV_OBJ_FLAG_USER_3)) lv_obj_remove_flag(line, HIDDEN_AS_LAST);
        return;
    }
}

static lv_obj_t *add_line(lv_obj_t *card, int32_t width)
{
    lv_obj_t *const line = lv_obj_create(card);
    lv_obj_add_flag(line, IS_LINE);
    lv_obj_remove_flag(line, LV_OBJ_FLAG_SCROLLABLE);       /* no scrollbar to work out in each repaint */
    lv_obj_set_size(line, width, 1);
    lv_obj_set_style_bg_color(line, UI_COLOR_DIVIDER, 0);
    lv_obj_set_style_bg_opa(line, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(line, 0, 0);
    lv_obj_set_style_radius(line, 0, 0);
    return line;
}

void ui_add_card_divider(lv_obj_t *card)
{
    if (ui_is_small_screen()) {
        add_line(card, LV_PCT(95));
        return;
    }
    show_the_last_line(card);
    lv_obj_add_flag(add_line(card, LV_PCT(100)), HIDDEN_AS_LAST);
}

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
