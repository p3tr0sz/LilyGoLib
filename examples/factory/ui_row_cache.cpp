/**
 * @file      ui_row_cache.cpp
 * @license   MIT
 *
 * A picture of a list row, drawn once and then copied.
 *
 * Measured on the T-Watch Ultra: while a list scrolls, most of a frame goes to
 * LVGL walking each row's children, reading their styles and laying out text,
 * once per strip of the screen. A row that has not changed does not need any
 * of that: its picture can be copied instead.
 *
 * The row keeps its real children. ui_row_cache_capture() draws them into an
 * RGB565 image in PSRAM. ui_row_cache_show() then makes the row a fully
 * transparent layer, which makes LVGL skip it and its children when drawing (they
 * still take clicks and keep their place in the layout), and the list draws
 * the image at the row's position from its own draw event
 * (ui_row_cache_draw_event). Showing the row "live" again reverses that, for
 * a press highlight or a drag.
 *
 * The image has no alpha, so the corners outside a rounded row are black:
 * use it only on a black background (UI_COLOR_BG).
 *
 * Who is cached, and when, is the caller's policy. This file only holds the
 * mechanism.
 */
#include "ui_define.h"

#define ROW_HOLDER_FLAG     LV_OBJ_FLAG_USER_1   /* on the child that owns the picture */
#define ROW_SHOWN_FLAG      LV_OBJ_FLAG_USER_3   /* on a row drawn as its picture */

static lv_obj_t *row_holder(lv_obj_t *row)
{
    uint32_t count = lv_obj_get_child_count(row);
    for (uint32_t i = 0; i < count; i++) {
        lv_obj_t *child = lv_obj_get_child(row, i);
        if (lv_obj_has_flag(child, ROW_HOLDER_FLAG)) return child;
    }
    return NULL;
}

static lv_draw_buf_t *row_buffer(lv_obj_t *row)
{
    lv_obj_t *holder = row_holder(row);
    return holder ? (lv_draw_buf_t *)lv_obj_get_user_data(holder) : NULL;
}

/* An always-hidden child that carries the picture, so it lives with the row. */
lv_obj_t *ui_row_cache_attach(lv_obj_t *row)
{
    lv_obj_t *holder = lv_obj_create(row);
    lv_obj_remove_style_all(holder);
    lv_obj_add_flag(holder, (lv_obj_flag_t)(ROW_HOLDER_FLAG | LV_OBJ_FLAG_IGNORE_LAYOUT | LV_OBJ_FLAG_HIDDEN));
    return holder;
}

bool ui_row_cache_has(lv_obj_t *row)
{
    return row_buffer(row) != NULL;
}

bool ui_row_cache_shown(lv_obj_t *row)
{
    return lv_obj_has_flag(row, ROW_SHOWN_FLAG);
}

void ui_row_cache_show(lv_obj_t *row, bool show)
{
    if (show == ui_row_cache_shown(row) || (show && !row_buffer(row))) return;
    if (show) lv_obj_add_flag(row, ROW_SHOWN_FLAG);
    else lv_obj_remove_flag(row, ROW_SHOWN_FLAG);
    /* opa_layered, not opa: LVGL returns from a fully transparent *layered*
     * object before it looks at anything else, children included. With plain
     * opa it still walks the whole row and only the pixels are skipped. */
    lv_obj_set_style_opa_layered(row, show ? LV_OPA_TRANSP : LV_OPA_COVER, 0);
}

bool ui_row_cache_capture(lv_obj_t *row)
{
    lv_obj_t *holder = row_holder(row);
    if (!holder) return false;
    ui_row_cache_drop(row);     /* live again, old picture freed */

    lv_draw_buf_t *buffer = lv_snapshot_take(row, LV_COLOR_FORMAT_RGB565);
    if (!buffer) return false;
    /* A display with swapped bytes gets a picture stored the same way, so
     * drawing it is a plain copy with no conversion pass. */
    if (lv_display_get_color_format(lv_obj_get_display(row)) == LV_COLOR_FORMAT_RGB565_SWAPPED) {
        lv_draw_sw_rgb565_swap(buffer->data, (buffer->header.stride / 2) * buffer->header.h);
        buffer->header.cf = LV_COLOR_FORMAT_RGB565_SWAPPED;
    }
    lv_obj_set_user_data(holder, buffer);
    return true;
}

void ui_row_cache_drop(lv_obj_t *row)
{
    lv_obj_t *holder = row_holder(row);
    lv_draw_buf_t *buffer = holder ? (lv_draw_buf_t *)lv_obj_get_user_data(holder) : NULL;
    if (!buffer) return;
    ui_row_cache_show(row, false);
    lv_obj_set_user_data(holder, NULL);
    lv_draw_buf_destroy(buffer);
}

/* LV_EVENT_DRAW_MAIN on the list: draw the picture of every row shown that way. */
void ui_row_cache_draw_event(lv_event_t *e)
{
    lv_obj_t *list = lv_event_get_current_target_obj(e);
    lv_layer_t *layer = lv_event_get_layer(e);
    uint32_t count = lv_obj_get_child_count(list);
    for (uint32_t i = 0; i < count; i++) {
        lv_obj_t *row = lv_obj_get_child(list, i);
        if (!lv_obj_has_flag(row, ROW_SHOWN_FLAG) || lv_obj_has_flag(row, LV_OBJ_FLAG_HIDDEN)) continue;
        if (row->coords.y2 < layer->_clip_area.y1 || row->coords.y1 > layer->_clip_area.y2) continue;
        lv_draw_buf_t *buffer = row_buffer(row);
        if (!buffer) continue;
        lv_draw_image_dsc_t dsc;
        lv_draw_image_dsc_init(&dsc);
        dsc.src = buffer;
        lv_draw_image(layer, &dsc, &row->coords);
    }
}
