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

/* A row's picture, and where it is plain.
 *
 * Most of a row is one flat colour (the card, the gap around it). Reading the
 * picture from PSRAM is what a scroll frame spends the most time on, so the
 * flat stretches are not read: `runs` lists, line by line, stretches to copy
 * from the picture and stretches to fill with one colour. */
#define RUN_FILL_MIN    12      /* shorter flat stretches are copied with their neighbours */
#define RUN_FILL        0x8000  /* in a run's length word: fill, the colour follows */

typedef struct {
    lv_draw_buf_t *buffer;
    uint16_t *runs;         /* per line: runs until the widths add up to the picture width */
    uint32_t *line_start;   /* index into runs of each line's first run */
} row_picture_t;

static row_picture_t *row_picture(lv_obj_t *row)
{
    lv_obj_t *holder = row_holder(row);
    return holder ? (row_picture_t *)lv_obj_get_user_data(holder) : NULL;
}

/* NULL also for a picture of when the row had another size: copying it would read past its end. */
static lv_draw_buf_t *row_buffer(lv_obj_t *row)
{
    row_picture_t *picture = row_picture(row);
    if (!picture) return NULL;
    lv_draw_buf_t *buffer = picture->buffer;
    const bool is_as_large = buffer->header.w == lv_area_get_width(&row->coords) && buffer->header.h == lv_area_get_height(&row->coords);
    return is_as_large ? buffer : NULL;
}

/* Writes one line's runs to `out` (or only counts them when out is NULL). */
static uint32_t encode_line(const uint16_t *px, int32_t width, uint16_t *out)
{
    uint32_t words = 0;
    int32_t x = 0, copy_from = 0;
    while (x < width) {
        int32_t same = 1;
        while (x + same < width && px[x + same] == px[x]) same++;
        if (same >= RUN_FILL_MIN) {
            if (x > copy_from) {
                if (out) out[words] = (uint16_t)(x - copy_from);
                words++;
            }
            if (out) {
                out[words] = (uint16_t)(RUN_FILL | same);
                out[words + 1] = px[x];
            }
            words += 2;
            copy_from = x + same;
        }
        x += same;
    }
    if (width > copy_from) {
        if (out) out[words] = (uint16_t)(width - copy_from);
        words++;
    }
    return words;
}

/* false: no memory, or a picture too wide for a run's length; it is then drawn the plain way. */
static bool picture_encode(row_picture_t *picture)
{
    const lv_draw_buf_t *buffer = picture->buffer;
    int32_t width = buffer->header.w, height = buffer->header.h;
    if (width >= RUN_FILL) return false;
    uint32_t words = 0;
    for (int32_t y = 0; y < height; y++) {
        words += encode_line((const uint16_t *)(buffer->data + y * buffer->header.stride), width, NULL);
    }
    picture->line_start = (uint32_t *)lv_malloc(sizeof(uint32_t) * height);
    picture->runs = (uint16_t *)lv_malloc(sizeof(uint16_t) * words);
    if (!picture->line_start || !picture->runs) {
        lv_free(picture->line_start);
        lv_free(picture->runs);
        picture->line_start = NULL;
        picture->runs = NULL;
        return false;
    }
    words = 0;
    for (int32_t y = 0; y < height; y++) {
        picture->line_start[y] = words;
        words += encode_line((const uint16_t *)(buffer->data + y * buffer->header.stride), width,
                             picture->runs + words);
    }
    return true;
}

/* Straight into the layer's buffer, when nothing stands between: same pixel
 * format, no draw task still waiting to paint over it. */
static bool picture_blit(lv_layer_t *layer, const row_picture_t *picture, const lv_area_t *coords)
{
    const lv_draw_buf_t *buffer = picture->buffer;
    if (!picture->runs || layer->color_format != buffer->header.cf) return false;
    /* What was drawn before this (the list's own background) must be in the
     * buffer already, or it would land on top of the picture. */
    if (layer->draw_task_head) lv_draw_dispatch();
    if (layer->draw_task_head) return false;
    lv_area_t clip;
    if (!lv_area_intersect(&clip, coords, &layer->_clip_area)) return true;
    if (!lv_area_intersect(&clip, &clip, &layer->buf_area)) return true;

    for (int32_t y = clip.y1; y <= clip.y2; y++) {
        uint16_t *dest = (uint16_t *)lv_draw_layer_go_to_xy(layer, 0, y - layer->buf_area.y1);
        if (!dest) return false;
        dest -= layer->buf_area.x1;     /* dest[x] is now screen column x */
        int32_t line = y - coords->y1;
        const uint16_t *src = (const uint16_t *)(buffer->data + line * buffer->header.stride) - coords->x1;
        const uint16_t *run = picture->runs + picture->line_start[line];
        int32_t x = coords->x1;
        while (x <= clip.x2 && x <= coords->x2) {
            uint16_t word = *run++;
            int32_t length = word & (RUN_FILL - 1);
            int32_t from = LV_MAX(x, clip.x1), to = LV_MIN(x + length - 1, clip.x2);
            if (word & RUN_FILL) {
                uint16_t colour = *run++;
                for (int32_t i = from; i <= to; i++) dest[i] = colour;
            } else if (to >= from) {
                lv_memcpy(dest + from, src + from, (size_t)(to - from + 1) * 2);
            }
            x += length;
        }
    }
    return true;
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
    row_picture_t *picture = (row_picture_t *)lv_malloc_zeroed(sizeof(row_picture_t));
    if (!picture) {
        lv_draw_buf_destroy(buffer);
        return false;
    }
    picture->buffer = buffer;
    picture_encode(picture);
    lv_obj_set_user_data(holder, picture);
    return true;
}

void ui_row_cache_drop(lv_obj_t *row)
{
    lv_obj_t *holder = row_holder(row);
    row_picture_t *picture = row_picture(row);
    if (!picture) return;
    ui_row_cache_show(row, false);
    lv_obj_set_user_data(holder, NULL);
    lv_draw_buf_destroy(picture->buffer);
    lv_free(picture->runs);
    lv_free(picture->line_start);
    lv_free(picture);
}

/* LV_EVENT_DRAW_MAIN on the list: draw the picture of every row shown that way. */
void ui_row_cache_draw_event(lv_event_t *e)
{
    lv_obj_t *list = lv_event_get_current_target_obj(e);
    lv_layer_t *layer = lv_event_get_layer(e);
    uint32_t count = lv_obj_get_child_count(list);
    for (uint32_t i = 0; i < count; i++) {
        lv_obj_t *row = lv_obj_get_child(list, i);
        /* Position first: it rules out nearly every row of a long list for free. */
        if (row->coords.y2 < layer->_clip_area.y1 || row->coords.y1 > layer->_clip_area.y2) continue;
        if (!lv_obj_has_flag(row, ROW_SHOWN_FLAG) || lv_obj_has_flag(row, LV_OBJ_FLAG_HIDDEN)) continue;
        lv_draw_buf_t *buffer = row_buffer(row);
        if (!buffer) continue;
        if (picture_blit(layer, row_picture(row), &row->coords)) continue;
        lv_draw_image_dsc_t dsc;
        lv_draw_image_dsc_init(&dsc);
        dsc.src = buffer;
        lv_draw_image(layer, &dsc, &row->coords);
    }
}
