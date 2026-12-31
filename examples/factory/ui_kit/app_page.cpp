/* The page with a title bar. Its children are the bar, the line under it and the content, in this order; then come the pages
 * that lie over it. */
#include "page.h"

#include "screen_size.h"
#include "styles.h"
#include "theme.h"
#include "title_bar.h"
#include "title_bar_hiding.h"

#include <lvgl.h>

static constexpr int32_t MARGIN = 8;
static constexpr int32_t MARGIN_ON_WATCH = 24;          /* its display has round corners */
static constexpr int32_t ABOVE_AND_BELOW = 8;
static constexpr int32_t BETWEEN = 8, BETWEEN_ON_WATCH = 12;
static constexpr int32_t SCROLLBAR = 3;
static constexpr uint32_t BAR_HIDES_AFTER_MS = 3000;

/* The encoder and the keys are for the new page only. */
static void empty_default_group()
{
    lv_group_t *const group = lv_group_get_default();
    if (!group) return;
    lv_group_remove_all_objs(group);
    lv_group_set_editing(group, false);
}

static lv_obj_t *create_page(lv_obj_t *parent)
{
    lv_obj_t *const page = lv_obj_create(parent);
    lv_obj_set_size(page, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(page, UI_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(page, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(page, 0, 0);
    lv_obj_set_style_radius(page, 0, 0);
    lv_obj_set_style_pad_all(page, 0, 0);
    lv_obj_remove_flag(page, LV_OBJ_FLAG_SCROLLABLE);
    return page;
}

/* A column that scrolls, below the bar. */
static lv_obj_t *add_content(lv_obj_t *page)
{
    const bool is_small = ui_is_small_screen();
    lv_obj_t *const content = lv_obj_create(page);
    lv_obj_set_size(content, LV_PCT(100), lv_display_get_vertical_resolution(nullptr) - ui_title_bar_height());
    lv_obj_set_style_bg_opa(content, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(content, 0, 0);
    lv_obj_set_style_radius(content, 0, 0);
    lv_obj_set_style_pad_hor(content, is_small ? MARGIN : MARGIN_ON_WATCH, 0);
    lv_obj_set_style_pad_ver(content, ABOVE_AND_BELOW, 0);
    lv_obj_set_style_pad_row(content, is_small ? BETWEEN : BETWEEN_ON_WATCH, 0);
    lv_obj_set_style_bg_color(content, UI_COLOR_ACCENT, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(content, LV_OPA_60, LV_PART_SCROLLBAR);
    lv_obj_set_style_width(content, SCROLLBAR, LV_PART_SCROLLBAR);
    lv_obj_set_style_radius(content, 2, LV_PART_SCROLLBAR);
    lv_obj_set_scroll_dir(content, LV_DIR_VER);         /* one row too wide would let a finger drag the page aside */
    lv_obj_set_flex_flow(content, LV_FLEX_FLOW_COLUMN);
    lv_obj_align(content, LV_ALIGN_TOP_MID, 0, ui_title_bar_height());
    lv_obj_set_user_data(content, page);
    return content;
}

lv_obj_t *ui_create_app_page(lv_obj_t *parent, const char *title, lv_event_cb_t back_cb)
{
    ui_styles_init();
    empty_default_group();
    lv_obj_t *const page = create_page(parent);
    const TitleBar title_bar = ui_create_title_bar(page, title, back_cb);
    lv_obj_t *const content = add_content(page);
    if (ui_title_bar_source().hides()) ui_app_page_enable_nav_auto_hide(content, BAR_HIDES_AFTER_MS);
    ui_enable_page_back(page, title_bar.back);
    return content;
}

void ui_destroy_app_page(lv_obj_t *content)
{
    if (!content) return;
    empty_default_group();
    if (lv_obj_t *const page = static_cast<lv_obj_t *>(lv_obj_get_user_data(content))) lv_obj_delete(page);
}
