#include "ui_app_list_row.h"

#include "ui_define.h"

#if FACTORY_WATCH_UI

#define APP_LIST_ICON_DISC       52
#define APP_LIST_ICON_SIZE       34
#define APP_LIST_MOST_HINT_LINES 2

lv_obj_t *app_list_add_end_label(lv_obj_t *row, const char *text)
{
    lv_obj_t *end = lv_label_create(row);
    lv_label_set_text(end, text);
    lv_obj_set_style_text_font(end, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(end, UI_COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_pad_hor(end, 12, 0);
    lv_obj_remove_flag(end, LV_OBJ_FLAG_SCROLLABLE);
    return end;
}

static void add_icon(lv_obj_t *row, const lv_image_dsc_t *image, const char *category)
{
    lv_obj_t *disc = lv_obj_create(row);
    lv_obj_set_size(disc, APP_LIST_ICON_DISC, APP_LIST_ICON_DISC);
    lv_obj_add_style(disc, &ui_styles.accent_btn, 0);
    /* Vivid/Expressive: tint each icon disc by the category. */
    if (ui_style_has_category_colors() && category) {
        lv_obj_set_style_bg_color(disc, lv_color_hex(ui_category_color(category)), 0);
    }
    lv_obj_set_style_radius(disc, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_pad_all(disc, 0, 0);
    lv_obj_remove_flag(disc, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(disc, LV_OBJ_FLAG_CLICKABLE);

    if (image) {
        lv_obj_t *icon = lv_image_create(disc);
        /* Pre-scaled icon: no image transform per frame while the list scrolls. */
        const lv_image_dsc_t *scaled = ui_icon_scaled(image, APP_LIST_ICON_SIZE);
        lv_obj_set_style_image_recolor(icon, lv_color_white(), 0);
        lv_obj_set_style_image_recolor_opa(icon, LV_OPA_COVER, 0);
        if (scaled) {
            lv_image_set_src(icon, scaled);
        } else {
            lv_image_set_src(icon, image);
            uint32_t img_max = LV_MAX(image->header.w, image->header.h);
            if (img_max > 0) lv_image_set_scale(icon, APP_LIST_ICON_SIZE * 256 / img_max);
        }
        lv_obj_set_size(icon, APP_LIST_ICON_SIZE, APP_LIST_ICON_SIZE);
        lv_image_set_inner_align(icon, LV_IMAGE_ALIGN_CENTER);
        lv_obj_remove_flag(icon, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_remove_flag(icon, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_center(icon);
    }
}

static void add_texts(lv_obj_t *row, const char *title, const char *hint)
{
    /* Title, with a hint beneath it when there is one. The two stack in a
     * transparent column that takes the row's free width, so both go on in the
     * next line rather than push the end label off. */
    lv_obj_t *textcol = lv_obj_create(row);
    lv_obj_remove_style_all(textcol);
    lv_obj_set_height(textcol, LV_SIZE_CONTENT);
    lv_obj_set_flex_grow(textcol, 1);
    lv_obj_set_flex_flow(textcol, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(textcol, 1, 0);
    lv_obj_remove_flag(textcol, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(textcol, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *name = lv_label_create(textcol);
    lv_label_set_text(name, title);
    lv_obj_set_style_text_font(name, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(name, UI_COLOR_TEXT_PRIMARY, 0);
    lv_obj_set_width(name, lv_pct(100));
    /* Leaves are not scrollable: a scrollable object has its scrollbar area
     * worked out on every repaint, which showed up in the scroll profile. */
    lv_obj_remove_flag(name, LV_OBJ_FLAG_SCROLLABLE);

    if (hint && hint[0]) {
        lv_obj_t *sub = lv_label_create(textcol);
        lv_label_set_text(sub, hint);
        lv_obj_set_style_text_font(sub, &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(sub, UI_COLOR_TEXT_SECONDARY, 0);
        lv_obj_set_width(sub, lv_pct(100));
        lv_obj_remove_flag(sub, LV_OBJ_FLAG_SCROLLABLE);
    }
}

lv_obj_t *app_list_row_create(lv_obj_t *parent, const lv_image_dsc_t *image, const char *category,
                              const char *title, const char *hint)
{
    /* Shared styles, so a theme change in Settings recolours the list too. */
    ui_styles_init();
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_set_size(row, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_add_style(row, &ui_styles.card, 0);
    lv_obj_set_style_bg_color(row, UI_COLOR_CARD_FOCUS, LV_STATE_PRESSED);
    lv_obj_set_style_bg_opa(row, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(row, 0, 0);
    lv_obj_set_style_radius(row, APP_LIST_ROW_H / 2, 0);
    /* Keep the SCROLLING rows cheap to repaint: drop the depth theme's
     * per-row vertical gradient and soft shadow (recomputed every frame while
     * a long list flings). Static cards elsewhere keep their depth; the list
     * is the one surface where the cost shows up as scroll lag. */
    lv_obj_set_style_bg_grad_dir(row, LV_GRAD_DIR_NONE, 0);
    lv_obj_set_style_shadow_width(row, 0, 0);
    lv_obj_set_style_shadow_opa(row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_pad_hor(row, (APP_LIST_ROW_H - APP_LIST_ICON_DISC) / 2, 0);
    /* LVGL does not centre in a minimum height, so the padding makes the row as high as a finger. */
    lv_obj_set_style_pad_ver(row, hint && hint[0] ? 12 : (APP_LIST_ROW_H - APP_LIST_ICON_DISC) / 2, 0);
    lv_obj_set_style_pad_column(row, 16, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);

    add_icon(row, image, category);
    add_texts(row, title, hint);
    lv_obj_add_flag(app_list_add_end_label(row, LV_SYMBOL_BARS), LV_OBJ_FLAG_HIDDEN);

    /* The row's picture sits between the disc (child 0) and the handle (last). */
    lv_obj_move_to_index(ui_row_cache_attach(row), 1);
    return row;
}

/* LVGL ends a text in dots once the height is set, and how many lines it takes shows in the layout. */
static void shorten_hint(lv_obj_t *row)
{
    const int32_t most = APP_LIST_MOST_HINT_LINES * lv_font_get_line_height(&lv_font_montserrat_14);
    lv_obj_t *hint = lv_obj_get_child(lv_obj_get_child(row, 2), 1);
    if (!hint || lv_obj_get_height(hint) <= most) return;
    lv_label_set_long_mode(hint, LV_LABEL_LONG_DOT);
    lv_obj_set_height(hint, most);
}

void app_list_shorten_hints(lv_obj_t *list)
{
    lv_obj_update_layout(list);
    for (uint32_t i = 0; i < lv_obj_get_child_count(list); i++) {
        lv_obj_t *row = lv_obj_get_child(list, i);
        if (lv_obj_get_user_data(row)) shorten_hint(row);       /* only a row that stands for something */
    }
}

#endif /* FACTORY_WATCH_UI */
