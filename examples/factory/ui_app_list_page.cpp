/**
 * @file  ui_app_list_page.cpp
 * @brief See ui_app_list_page.h.
 */
#include "ui_define.h"
#include "ui_app_list_page.h"
#include "ui_kit/fonts.h"
#include "ui_kit/title_bar.h"

#if FACTORY_WATCH_UI

#define APP_LIST_PAD_HOR       UI_SCREEN_MARGIN

int32_t app_list_page_row_distance(const AppListPage &page, const lv_obj_t *row)
{
    if (row->coords.y2 < page.scroll->coords.y1) return page.scroll->coords.y1 - row->coords.y2;
    if (row->coords.y1 > page.scroll->coords.y2) return row->coords.y1 - page.scroll->coords.y2;
    return 0;
}

/* Work out the scrollbar from the list's scroll position, once per scroll
 * step. LVGL's own scrollbar measures every row for each strip of the screen
 * it draws, which was 7% of a scroll frame. */
void app_list_page_measure_bar(AppListPage &page)
{
    page.bar_length = 0;
    int32_t view = lv_obj_get_height(page.scroll);
    int32_t above = lv_obj_get_scroll_top(page.scroll);
    int32_t below = lv_obj_get_scroll_bottom(page.scroll);
    int32_t content = view + above + below;
    if (content <= view || view <= 0) return;
    page.bar_length = LV_MAX(view * view / content, 24);
    int32_t travel = view - page.bar_length;
    page.bar_offset = LV_CLAMP(0, (int32_t)((int64_t)above * travel / (content - view)), travel);
}

static void scroll_cb(lv_event_t *e)
{
    /* The scroll itself repaints the list. */
    app_list_page_measure_bar(*static_cast<AppListPage *>(lv_event_get_user_data(e)));
}

/* LV_EVENT_DRAW_POST on the list: the scrollbar, over the rows. */
static void draw_bar_cb(lv_event_t *e)
{
    const AppListPage &page = *static_cast<const AppListPage *>(lv_event_get_user_data(e));
    if (page.bar_length <= 0) return;
    lv_obj_t *list = lv_event_get_current_target_obj(e);
    lv_area_t area;
    area.x2 = list->coords.x2 - 3;
    area.x1 = area.x2 - 2;
    area.y1 = list->coords.y1 + page.bar_offset;
    area.y2 = area.y1 + page.bar_length - 1;
    lv_draw_rect_dsc_t dsc;
    lv_draw_rect_dsc_init(&dsc);
    dsc.bg_color = page.bar_color;
    dsc.bg_opa = LV_OPA_60;
    dsc.radius = 2;
    lv_draw_rect(lv_event_get_layer(e), &dsc, &area);
}

void app_list_page_drop_pictures(const AppListPage &page)
{
    const uint32_t children = lv_obj_get_child_count(page.scroll);
    for (uint32_t i = 0; i < children; i++) {
        lv_obj_t *row = lv_obj_get_child(page.scroll, i);
        if (lv_obj_get_user_data(row)) ui_row_cache_drop(row);
    }
}

void app_list_page_drop_hidden_pictures(const AppListPage &page)
{
    const uint32_t children = lv_obj_get_child_count(page.scroll);
    for (uint32_t i = 0; i < children; i++) {
        lv_obj_t *row = lv_obj_get_child(page.scroll, i);
        if (lv_obj_get_user_data(row) && app_list_page_row_distance(page, row) > 0) ui_row_cache_drop(row);
    }
}

static void add_title(AppListPage &page)
{
    /* Title bar, as on the pages of the apps, the time under it. */
    lv_obj_t *title = lv_obj_create(page.root);
    lv_obj_remove_style_all(title);
    lv_obj_set_size(title, LV_PCT(100), ui_title_bar_height());
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_pad_bottom(title, 5, 0);
    lv_obj_set_flex_flow(title, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(title, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_remove_flag(title, LV_OBJ_FLAG_SCROLLABLE);
    page.title = title;
    page.title_label = lv_label_create(title);
    lv_obj_set_style_text_font(page.title_label, ui_title_font(), 0);
    lv_obj_set_style_text_color(page.title_label, UI_COLOR_TEXT_PRIMARY, 0);
    page.time = lv_label_create(title);
    lv_obj_set_style_text_font(page.time, ui_title_time_font(), 0);
    lv_obj_set_style_text_color(page.time, UI_COLOR_TEXT_SECONDARY, 0);
    lv_label_set_text(page.time, "--:--");
}

static void add_scroll(AppListPage &page)
{
    lv_obj_t *scroll = lv_obj_create(page.root);
    lv_obj_set_size(scroll, LV_PCT(100), lv_display_get_vertical_resolution(NULL) - ui_title_bar_height());
    lv_obj_align(scroll, LV_ALIGN_TOP_MID, 0, ui_title_bar_height());
    lv_obj_set_style_bg_opa(scroll, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(scroll, 0, 0);
    lv_obj_set_style_radius(scroll, 0, 0);
    lv_obj_set_style_pad_hor(scroll, APP_LIST_PAD_HOR, 0);
    lv_obj_set_style_pad_top(scroll, 4, 0);
    lv_obj_set_style_pad_bottom(scroll, 24, 0);
    lv_obj_set_style_pad_row(scroll, APP_LIST_ROW_GAP, 0);
    lv_obj_set_flex_flow(scroll, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_scroll_dir(scroll, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(scroll, LV_SCROLLBAR_MODE_OFF);   /* see app_list_page_measure_bar() */
    /* The theme brightens LVGL's scrollbar while an object scrolls, with an
     * 80 ms fade, and every step of a fade redraws the whole object. The list
     * hides that bar and draws its own, so here the fade only cost two or
     * three full list redraws after each scroll stop. */
    lv_obj_remove_style(scroll, NULL, (lv_style_selector_t)LV_PART_SCROLLBAR | (lv_style_selector_t)LV_STATE_SCROLLED);
    lv_obj_add_event_cb(scroll, draw_bar_cb, LV_EVENT_DRAW_POST, &page);
    lv_obj_add_event_cb(scroll, ui_row_cache_draw_event, LV_EVENT_DRAW_MAIN, NULL);
    lv_obj_add_event_cb(scroll, scroll_cb, LV_EVENT_SCROLL, &page);
    page.scroll = scroll;
}

void app_list_page_create(AppListPage &page, lv_obj_t *parent)
{
    page = {};
    page.bar_color = UI_COLOR_ACCENT;
    lv_obj_t *root = lv_obj_create(parent);
    lv_obj_set_size(root, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(root, UI_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(root, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(root, 0, 0);
    lv_obj_set_style_radius(root, 0, 0);
    lv_obj_set_style_pad_all(root, 0, 0);
    lv_obj_remove_flag(root, LV_OBJ_FLAG_SCROLLABLE);
    page.root = root;
    add_title(page);
    add_scroll(page);
}

#endif /* FACTORY_WATCH_UI */
