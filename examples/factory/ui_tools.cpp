/**
 * @file      ui_tools.cpp
 * @author    Lewis He (lewishe@outlook.com)
 * @license   MIT
 * @copyright Copyright (c) 2025  ShenZhen XinYuan Electronic Technology Co., Ltd
 * @date      2025-01-05
 *
 */
#include "ui_define.h"
#include "ui_watch_shell.h"
#include "shell/app_host.h"
#include "ui_kit/click_soon.h"
#include "ui_kit/key_holder.h"
#include "ui_kit/message_view.h"
#include "ui_kit/page_slide.h"
#include "ui_kit/screen_size.h"
#include "ui_kit/try_build.h"
#include "ui_kit/widget_life.h"

#include <new>

LV_FONT_DECLARE(font_alibaba_12);
LV_FONT_DECLARE(font_alibaba_24);

#define UI_NAV_AUTO_HIDE_HOT_ZONE_PX    28
#define UI_NAV_AUTO_HIDE_SWIPE_MIN_PX   8

typedef struct {
    lv_obj_t *root;
    lv_obj_t *content;
    lv_obj_t *nav;
    lv_obj_t *divider;
    lv_timer_t *timer;
    uint32_t timeout_ms;
    bool hidden;
    bool enabled;
} ui_nav_auto_hide_t;

#if defined(ARDUINO_T_LORA_PAGER)
typedef struct {
    lv_obj_t *root;
    lv_obj_t *back_button;
    lv_obj_t *top_layer;
    lv_indev_t *keyboard;
    bool back_pending;
} ui_keyboard_navigation_t;

/* A page may lie over another one; the keys are for the upper one, and for the lower one again after that. */
static int ui_pages_with_keyboard = 0;

static lv_key_t ui_app_page_keyboard_remap_cb(lv_indev_t *indev, lv_key_t key)
{
    (void)indev;
    if (hw_get_keyboard_navigation_enabled() && key == LV_KEY_BACKSPACE) {
        return LV_KEY_ESC;
    }
    return key;
}

static void ui_app_page_keyboard_back_async_cb(void *user_data)
{
    ui_keyboard_navigation_t *state = (ui_keyboard_navigation_t *)user_data;
    if (!state) return;

    state->back_pending = false;
    if (state->back_button && ui_exists(state->back_button)) {
        lv_obj_send_event(state->back_button, LV_EVENT_CLICKED, state->keyboard);
    }
}

static void ui_app_page_keyboard_event_cb(lv_event_t *e)
{
    ui_keyboard_navigation_t *state = (ui_keyboard_navigation_t *)lv_event_get_user_data(e);
    if (!state || !hw_get_keyboard_navigation_enabled() ||
            !state->back_button || !ui_exists(state->back_button)) {
        return;
    }
    if (lv_event_get_key(e) != LV_KEY_ESC || ui_is_page_covered(state->root)) {
        return;
    }

    lv_event_stop_processing(e);
    lv_indev_wait_release(state->keyboard);
    if (!state->back_pending) {
        state->back_pending =
            lv_async_call(ui_app_page_keyboard_back_async_cb, state) == LV_RESULT_OK;
    }
}

static lv_obj_tree_walk_res_t ui_app_page_keyboard_bubble_walk_cb(lv_obj_t *obj, void *user_data)
{
    lv_obj_t *root = (lv_obj_t *)user_data;
    if (obj != root) {
        lv_obj_add_flag(obj, LV_OBJ_FLAG_EVENT_BUBBLE);
    }
    return LV_OBJ_TREE_WALK_NEXT;
}

static void ui_app_page_keyboard_child_created_cb(lv_event_t *e)
{
    lv_obj_t *child = (lv_obj_t *)lv_event_get_param(e);
    lv_obj_t *root = lv_event_get_current_target_obj(e);
    if (child && root) {
        lv_obj_tree_walk(child, ui_app_page_keyboard_bubble_walk_cb, root);
    }
}

static void ui_app_page_keyboard_delete_cb(lv_event_t *e)
{
    ui_keyboard_navigation_t *state = (ui_keyboard_navigation_t *)lv_event_get_user_data(e);
    if (!state) return;

    if (state->back_pending) {
        lv_async_call_cancel(ui_app_page_keyboard_back_async_cb, state);
        state->back_pending = false;
    }
    if (--ui_pages_with_keyboard == 0) {
        lv_indev_set_key_remap_cb(state->keyboard, NULL);
    }
    if (state->top_layer && ui_exists(state->top_layer)) {
        lv_obj_remove_event_cb_with_user_data(state->top_layer,
                                              ui_app_page_keyboard_event_cb, state);
        lv_obj_remove_event_cb_with_user_data(state->top_layer,
                                              ui_app_page_keyboard_child_created_cb, state);
    }
    lv_free(state);
}

static void ui_app_page_enable_keyboard_navigation(lv_obj_t *root, lv_obj_t *back_button)
{
    lv_indev_t *keyboard = lv_get_keyboard_indev();
    if (!root || !back_button || !keyboard) return;

    ui_keyboard_navigation_t *state =
        (ui_keyboard_navigation_t *)lv_malloc(sizeof(ui_keyboard_navigation_t));
    if (!state) return;

    ui_pages_with_keyboard++;
    state->root = root;
    state->back_button = back_button;
    state->top_layer = lv_layer_top();
    state->keyboard = keyboard;
    state->back_pending = false;
    lv_indev_set_key_remap_cb(keyboard, ui_app_page_keyboard_remap_cb);
    lv_obj_add_event_cb(root, ui_app_page_keyboard_event_cb, LV_EVENT_KEY, state);
    lv_obj_add_event_cb(root, ui_app_page_keyboard_child_created_cb, LV_EVENT_CHILD_CREATED, state);
    lv_obj_add_event_cb(root, ui_app_page_keyboard_delete_cb, LV_EVENT_DELETE, state);
    lv_obj_tree_walk(root, ui_app_page_keyboard_bubble_walk_cb, root);
    if (state->top_layer) {
        lv_obj_add_event_cb(state->top_layer, ui_app_page_keyboard_event_cb, LV_EVENT_KEY, state);
        lv_obj_add_event_cb(state->top_layer, ui_app_page_keyboard_child_created_cb,
                            LV_EVENT_CHILD_CREATED, state);
        lv_obj_tree_walk(state->top_layer, ui_app_page_keyboard_bubble_walk_cb, state->top_layer);
    }
}
#endif

static int32_t ui_app_page_bottom_bar_height(void)
{
    return 0;
}

static void ui_app_page_nav_set_hidden(ui_nav_auto_hide_t *state, bool hidden)
{
    if (!state || !state->content || !state->nav || !state->divider) return;
    if (!ui_exists(state->content) || !ui_exists(state->nav) || !ui_exists(state->divider)) return;
    if (state->hidden == hidden) return;

    state->hidden = hidden;
    const int32_t screen_h = lv_display_get_vertical_resolution(NULL);
    const int32_t bottom_bar_h = ui_app_page_bottom_bar_height();

    if (hidden) {
        lv_obj_add_flag(state->nav, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(state->divider, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_height(state->content, screen_h - bottom_bar_h);
        lv_obj_align(state->content, LV_ALIGN_TOP_MID, 0, 0);
    } else {
        lv_obj_remove_flag(state->nav, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(state->divider, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_height(state->content, screen_h - (UI_APP_NAV_H + 1) - bottom_bar_h);
        lv_obj_align(state->content, LV_ALIGN_TOP_MID, 0, UI_APP_NAV_H + 1);
    }
}

static void ui_app_page_nav_auto_hide_timer_cb(lv_timer_t *timer)
{
    ui_nav_auto_hide_t *state = (ui_nav_auto_hide_t *)lv_timer_get_user_data(timer);
    if (!state || !state->enabled) return;
    if (!state->content || !state->nav || !state->divider ||
            !ui_exists(state->content) ||
            !ui_exists(state->nav) ||
            !ui_exists(state->divider)) {
        lv_timer_pause(timer);
        return;
    }
    ui_app_page_nav_set_hidden(state, true);
}

static void ui_app_page_nav_activity_cb(lv_event_t *e)
{
    ui_nav_auto_hide_t *state = (ui_nav_auto_hide_t *)lv_event_get_user_data(e);
    if (!state) return;
    if (!state->enabled) return;

    bool should_show = !state->hidden;
    lv_event_code_t code = lv_event_get_code(e);

    if (state->hidden) {
        should_show = false;

        if (code == LV_EVENT_PRESSED) {
            lv_indev_t *indev = lv_event_get_indev(e);
            lv_point_t point = {};
            if (indev) {
                lv_indev_get_point(indev, &point);
                should_show = point.y <= UI_NAV_AUTO_HIDE_HOT_ZONE_PX;
            }
        } else if (code == LV_EVENT_SCROLL || code == LV_EVENT_GESTURE) {
            lv_indev_t *indev = lv_event_get_indev(e);
            if (indev) {
                if (code == LV_EVENT_GESTURE) {
                    should_show = lv_indev_get_gesture_dir(indev) == LV_DIR_TOP;
                } else {
                    lv_point_t vect = {};
                    lv_indev_get_vect(indev, &vect);
                    should_show = vect.y < -UI_NAV_AUTO_HIDE_SWIPE_MIN_PX;
                }
            }
        } else if (code == LV_EVENT_KEY) {
            should_show = true;
        }
    }

    if (!should_show) return;

    ui_app_page_nav_set_hidden(state, false);
    if (state->timer) {
        lv_timer_reset(state->timer);
    }
}

static void ui_app_page_nav_release(ui_nav_auto_hide_t *state)
{
    if (!state) return;

    if (state->timer) {
        lv_timer_del(state->timer);
        state->timer = NULL;
    }
    if (state->content && ui_exists(state->content)) {
        lv_obj_remove_event_cb_with_user_data(state->content, NULL, state);
    }
    if (state->root && ui_exists(state->root)) {
        lv_obj_set_user_data(state->root, NULL);
    }
    state->root = NULL;
    state->content = NULL;
    state->nav = NULL;
    state->divider = NULL;
    state->enabled = false;
    lv_free(state);
}

static void ui_app_page_nav_delete_cb(lv_event_t *e)
{
    ui_nav_auto_hide_t *state = (ui_nav_auto_hide_t *)lv_event_get_user_data(e);
    ui_app_page_nav_release(state);
}

static lv_obj_tree_walk_res_t ui_app_page_nav_bubble_walk_cb(lv_obj_t *obj, void *user_data)
{
    ui_nav_auto_hide_t *state = (ui_nav_auto_hide_t *)user_data;
    if (state && obj != state->content) {
        lv_obj_add_flag(obj, LV_OBJ_FLAG_EVENT_BUBBLE);
    }
    return LV_OBJ_TREE_WALK_NEXT;
}

static void ui_app_page_nav_child_created_cb(lv_event_t *e)
{
    ui_nav_auto_hide_t *state = (ui_nav_auto_hide_t *)lv_event_get_user_data(e);
    lv_obj_t *child = (lv_obj_t *)lv_event_get_param(e);
    if (!state || !child) return;

    lv_obj_tree_walk(child, ui_app_page_nav_bubble_walk_cb, state);
}

lv_obj_t *ui_create_process_bar(lv_obj_t *parent, const char *title)
{
    lv_obj_t *cont = lv_obj_create(parent);
    lv_obj_set_size(cont, lv_pct(100), lv_pct(100));
    lv_obj_set_style_bg_color(cont, UI_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(cont, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(cont, 0, 0);
    lv_obj_set_style_radius(cont, 0, 0);
    lv_obj_center(cont);

    lv_obj_t *bar = lv_bar_create(cont);
    lv_obj_set_size(bar, 200, 8);
    lv_obj_center(bar);
    lv_obj_set_user_data(bar, cont);
    lv_bar_set_value(bar, 0, LV_ANIM_ON);
    lv_obj_set_style_radius(bar, 4, LV_PART_MAIN);
    lv_obj_set_style_radius(bar, 4, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(bar, UI_COLOR_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(bar, UI_COLOR_ACCENT, LV_PART_INDICATOR);

    lv_obj_t *label = lv_label_create(cont);
    lv_label_set_text(label, title);
    lv_obj_set_style_text_color(label, UI_COLOR_TEXT_SECONDARY, LV_PART_MAIN);
    lv_obj_align_to(label, bar, LV_ALIGN_OUT_BOTTOM_MID, 0, 16);

    return bar;
}

lv_obj_t *ui_create_option(lv_obj_t *parent, const char *title, const char *symbol_txt, lv_obj_t *(*widget_create)(lv_obj_t *parent), lv_event_cb_t btn_event_cb)
{
    lv_obj_t *cont;
    lv_obj_t *label;
    lv_obj_t *obj;
    lv_obj_t *btn;
    cont = lv_menu_cont_create(parent);

    label = lv_label_create(cont);
    lv_obj_set_width(label, lv_pct(25));
    lv_label_set_text(label, title);
    obj = widget_create(cont);
    if (symbol_txt) {
        lv_obj_set_size(obj, lv_pct(55), 40);
    } else {
        lv_obj_set_size(obj, lv_pct(65), 40);
    }
    lv_obj_set_style_outline_color(obj, UI_COLOR_ACCENT, LV_STATE_FOCUS_KEY);

    if (symbol_txt) {
        btn = lv_btn_create(cont);
        if (btn_event_cb) {
            lv_obj_add_event_cb(btn, btn_event_cb, LV_EVENT_CLICKED, NULL);
        }
        lv_obj_set_size(btn, lv_pct(12), 40);
        label = lv_label_create(btn);
        lv_obj_center(label);
        lv_label_set_text(label, symbol_txt);
    }
    return cont;
}

/* For the apps that are not rewritten yet; the others have MessageBox (ui_kit/message_box.h). */
void destroy_msgbox(lv_obj_t *msgbox)
{
    if (msgbox) lv_msgbox_close(msgbox);
}

static void ui_msgbox_keyboard_back_cb(lv_event_t *e)
{
    if (!hw_get_keyboard_navigation_enabled()) return;

    uint32_t key = lv_event_get_key(e);
    if (key != LV_KEY_BACKSPACE && key != LV_KEY_ESC) return;

    lv_event_stop_bubbling(e);
    lv_event_stop_processing(e);
    lv_indev_t *indev = lv_indev_active();
    if (indev) {
        lv_indev_wait_release(indev);
    }
    ui_click_soon((lv_obj_t *)lv_event_get_user_data(e));
}

void ui_enable_message_back(lv_obj_t *box, lv_obj_t *button)
{
    lv_obj_t *footer = lv_msgbox_get_footer(box);
    for (uint32_t i = 0; i < lv_obj_get_child_count(footer); ++i) {
        lv_obj_add_event_cb(lv_obj_get_child(footer, i), ui_msgbox_keyboard_back_cb,
                            (lv_event_code_t)(LV_EVENT_KEY | LV_EVENT_PREPROCESS), button);
    }
#if FACTORY_WATCH_UI
    ui_enable_edge_swipe_back(box, button, LV_EVENT_CLICKED);
#endif
}

lv_obj_t *create_msgbox(lv_obj_t *parent, const char *title_txt,
                        const char *msg_txt, const char **btns,
                        lv_event_cb_t btns_event_cb, void *user_data)
{
    LV_UNUSED(parent);
    size_t count = 0;
    while (btns[count] && btns[count][0] != '\0') count++;
    lv_obj_t *box = NULL;
    try {
        box = ui_show_message(title_txt, msg_txt, btns, count);
    } catch (const std::bad_alloc &) {
        ui_say_no_memory();
        KeyHolder::end_held_press();
        return NULL;
    }
    for (size_t i = 0; i < count; i++) {
        lv_obj_add_event_cb(ui_message_button(box, i), btns_event_cb, LV_EVENT_CLICKED, user_data);
    }
    KeyHolder::end_held_press();
    return ui_exists(box) ? box : NULL;     /* whoever let go of a key may have closed it */
}

lv_obj_t *create_text(lv_obj_t *parent, const char *icon, const char *txt,
                      lv_menu_builder_variant_t builder_variant)
{
    lv_obj_t *obj = lv_menu_cont_create(parent);

    lv_obj_t *img = NULL;
    lv_obj_t *label = NULL;

    if (icon) {
        img = lv_image_create(obj);
        lv_image_set_src(img, icon);
    }

    if (txt) {
        label = lv_label_create(obj);
        lv_label_set_text(label, txt);
        lv_label_set_long_mode(label, LV_LABEL_LONG_SCROLL_CIRCULAR);
        lv_obj_set_flex_grow(label, 1);
    }

    if (builder_variant == LV_MENU_ITEM_BUILDER_VARIANT_2 && icon && txt) {
        lv_obj_add_flag(img, LV_OBJ_FLAG_FLEX_IN_NEW_TRACK);
        lv_obj_swap(img, label);
    }

    return obj;
}

lv_obj_t *create_slider(lv_obj_t *parent, const char *icon, const char *txt, int32_t min, int32_t max,
                        int32_t val, lv_event_cb_t cb, lv_event_code_t filter)
{
    lv_obj_t *obj = create_text(parent, icon, txt, LV_MENU_ITEM_BUILDER_VARIANT_2);

    lv_obj_t *slider = lv_slider_create(obj);
    lv_obj_set_flex_grow(slider, 1);
    lv_slider_set_range(slider, min, max);
    lv_slider_set_value(slider, val, LV_ANIM_OFF);
    ui_prepare_slider_for_encoder(slider);

    if (cb != NULL) {
        lv_obj_add_event_cb(slider, cb, filter, NULL);
    }

    if (icon == NULL) {
        lv_obj_add_flag(slider, LV_OBJ_FLAG_FLEX_IN_NEW_TRACK);
    }

    return slider;
}

lv_obj_t *create_switch(lv_obj_t *parent, const char *icon, const char *txt, bool chk, lv_event_cb_t cb)
{
    lv_obj_t *obj = create_text(parent, icon, txt, LV_MENU_ITEM_BUILDER_VARIANT_1);

    lv_obj_t *sw = lv_switch_create(obj);
    lv_obj_add_state(sw, chk ? LV_STATE_CHECKED : LV_STATE_DEFAULT);
    lv_obj_add_event_cb(sw, cb, LV_EVENT_VALUE_CHANGED, NULL);
    return sw;
}

lv_obj_t *create_button(lv_obj_t *parent, const char *icon, const char *txt, lv_event_cb_t cb)
{
    lv_obj_t *obj = create_text(parent, icon, txt, LV_MENU_ITEM_BUILDER_VARIANT_1);
    lv_obj_t *btn = lv_btn_create(obj);
    lv_obj_set_size(btn, lv_pct(10), lv_pct(100));
    if (cb) {
        lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);
    }
    return obj;
}

lv_obj_t *create_label(lv_obj_t *parent, const char *icon, const char *txt, const char *default_text)
{
    lv_obj_t *obj = create_text(parent, icon, txt, LV_MENU_ITEM_BUILDER_VARIANT_1);
    if (default_text) {
        lv_obj_t *label = lv_label_create(obj);
        lv_label_set_text(label, default_text);
        return label;
    }
    return obj;
}

lv_obj_t *create_dropdown(lv_obj_t *parent, const char *icon, const char *txt, const char *options, uint8_t default_sel, lv_event_cb_t cb)
{
    lv_obj_t *obj = create_text(parent, icon, txt, LV_MENU_ITEM_BUILDER_VARIANT_1);
    lv_obj_t *dd = lv_dropdown_create(obj);
    lv_dropdown_set_options(dd, options);
    lv_dropdown_set_selected(dd, default_sel);
    ui_prepare_dropdown_for_encoder(dd);
    if (cb) {
        lv_obj_add_event_cb(dd, cb, LV_EVENT_VALUE_CHANGED, NULL);
    }
    return dd;
}



static void float_button_event_cb(lv_event_t * e)
{
    lv_obj_t *obj = lv_event_get_target_obj(e);
    lv_obj_send_event(obj, LV_EVENT_CLICKED, NULL);
}

lv_obj_t *create_floating_button(lv_event_cb_t event_cb, void* user_data)
{
    /* No-op: nav bar back button in ui_create_app_page handles back navigation */
    return NULL;
}


lv_obj_t *create_radius_button(lv_obj_t *parent, const void *image, lv_event_cb_t event_cb, void* user_data)
{
    lv_obj_t *float_btn = lv_btn_create(parent);
    lv_obj_set_size(float_btn, FLOAT_BUTTON_WIDTH, FLOAT_BUTTON_HEIGHT);
    lv_obj_add_flag(float_btn, LV_OBJ_FLAG_FLOATING);
    lv_obj_add_event_cb(float_btn, event_cb, LV_EVENT_CLICKED, user_data);
    lv_obj_set_style_radius(float_btn, LV_RADIUS_CIRCLE, 0);
    if (image) {
        lv_obj_set_style_bg_image_src(float_btn, image, 0);
    }
    lv_obj_set_style_text_font(float_btn, lv_theme_get_font_large(float_btn), 0);
    lv_obj_set_style_bg_color(float_btn, UI_COLOR_ACCENT, 0);
    ui_add_accent_focus_style(float_btn);
    return float_btn;
}

lv_obj_t *create_menu(lv_obj_t *parent, lv_event_cb_t event_cb)
{
    lv_obj_t *menu = lv_menu_create(parent);
#ifndef USING_TOUCHPAD
    lv_menu_set_mode_root_back_button(menu, LV_MENU_ROOT_BACK_BUTTON_ENABLED);
#endif
    lv_obj_add_event_cb(menu, event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_set_size(menu, LV_PCT(100), LV_PCT(100));
    lv_obj_center(menu);
    lv_obj_set_style_bg_color(menu, UI_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(menu, LV_OPA_COVER, 0);
    return menu;
}

#ifndef ARDUINO
lv_indev_t *lv_get_encoder_indev()
{
    lv_indev_t *indev = lv_indev_get_next(NULL);
    while (indev) {
        if (lv_indev_get_type(indev) == LV_INDEV_TYPE_ENCODER) {
            return indev;
        }
        indev = lv_indev_get_next(indev);
    }
    return NULL;
}


lv_indev_t *lv_get_keyboard_indev()
{
    lv_indev_t *indev = lv_indev_get_next(NULL);
    while (indev) {
        if (lv_indev_get_type(indev) == LV_INDEV_TYPE_KEYPAD) {
            return indev;
        }
        indev = lv_indev_get_next(indev);
    }
    return NULL;
}
#endif

void disable_input_devices()
{
    hw_disable_input_devices();
    lv_indev_enable(lv_get_encoder_indev(), false);
    if (hw_has_keyboard()) {
        lv_indev_enable(lv_get_keyboard_indev(), false);
    }
}

void enable_input_devices()
{
    hw_enable_input_devices();
    lv_indev_enable(lv_get_encoder_indev(), true);
    if (hw_has_keyboard()) {
        lv_indev_enable(lv_get_keyboard_indev(), true);
    }
}

bool is_screen_small()
{
    return ui_is_small_screen();
}

/* ============================================================
 *  New card-style UI components
 * ============================================================ */

#if FACTORY_WATCH_UI
/* Watch pages show the time in the header, since there is no status bar. */
static void ui_app_page_clock_update(lv_obj_t *label)
{
    struct tm timeinfo = {0};
    hw_get_date_time(timeinfo);
    ui_label_set_text_fmt_if_changed(label, "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
}

static void ui_app_page_clock_timer_cb(lv_timer_t *timer)
{
    ui_app_page_clock_update((lv_obj_t *)lv_timer_get_user_data(timer));
}

static void ui_app_page_clock_delete_cb(lv_event_t *e)
{
    lv_timer_delete((lv_timer_t *)lv_event_get_user_data(e));
}
#endif

lv_obj_t *ui_create_app_page(lv_obj_t *parent, const char *title, lv_event_cb_t back_cb)
{
    ui_styles_init();

    lv_group_t *group = lv_group_get_default();
    if (group) {
        lv_group_remove_all_objs(group);
        lv_group_set_editing(group, false);
    }

    /* Root container filling parent */
    lv_obj_t *page = lv_obj_create(parent);
    lv_obj_set_size(page, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(page, UI_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(page, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(page, 0, 0);
    lv_obj_set_style_radius(page, 0, 0);
    lv_obj_set_style_pad_all(page, 0, 0);
    lv_obj_remove_flag(page, LV_OBJ_FLAG_SCROLLABLE);

    /* Top navigation bar */
    lv_obj_t *nav = lv_obj_create(page);
    lv_obj_set_size(nav, LV_PCT(100), UI_APP_NAV_H);
    lv_obj_set_style_bg_color(nav, UI_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(nav, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(nav, 0, 0);
    lv_obj_set_style_radius(nav, 0, 0);
    lv_obj_set_style_pad_hor(nav, 8, 0);
    lv_obj_remove_flag(nav, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(nav, LV_ALIGN_TOP_MID, 0, 0);

    /* Back button — colors from shared styles (updated on theme change) */
    lv_obj_t *back_btn = lv_btn_create(nav);
    lv_obj_set_size(back_btn, 28, 28);
    lv_obj_set_style_radius(back_btn, 14, 0);
    lv_obj_set_style_pad_all(back_btn, 0, 0);
    lv_obj_set_style_min_width(back_btn, 28, 0);
    lv_obj_set_style_max_width(back_btn, 28, 0);
    lv_obj_set_style_min_height(back_btn, 28, 0);
    lv_obj_set_style_max_height(back_btn, 28, 0);
    lv_obj_set_style_border_width(back_btn, 1, 0);
    lv_obj_set_style_border_color(back_btn, UI_COLOR_DIVIDER, 0);
    lv_obj_align(back_btn, LV_ALIGN_LEFT_MID, 0, 0);

    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, LV_SYMBOL_LEFT);
    lv_obj_add_style(back_label, &ui_styles.accent_text, 0);
    lv_obj_set_style_text_font(back_label, &lv_font_montserrat_16, 0);
    lv_obj_center(back_label);

    if (back_cb) {
        lv_obj_add_event_cb(back_btn, back_cb, LV_EVENT_CLICKED, NULL);
    }
    lv_obj_add_flag(back_btn, LV_OBJ_FLAG_SCROLL_ON_FOCUS);

    /* Title */
    lv_obj_t *title_label = lv_label_create(nav);
    lv_label_set_text(title_label, title);
    const lv_font_t *title_font = is_screen_small() ? &font_alibaba_12 : &font_alibaba_24;
    lv_obj_set_style_text_font(title_label, title_font, 0);
    lv_obj_set_style_text_color(title_label, UI_COLOR_TEXT_PRIMARY, 0);
    lv_obj_center(title_label);
#if FACTORY_WATCH_UI
    /* Title on the left, clock on the right, both inside the corner curve: they sit
     * at the bottom of the bar, where the curve is shallowest, and stay
     * UI_NAV_CORNER_INSET from the edges. The title is one line (a fixed height
     * makes LONG_DOT end it with dots instead of wrapping out of the bar) and stops
     * short of the clock. */
    const int32_t nav_inset = UI_NAV_CORNER_INSET - 8;   /* nav pads 8 itself */
    const int32_t nav_bottom = -4;                       /* text bottom above the divider */
    const int32_t clock_w = 58;                          /* "00:00" at 20 px */
    lv_label_set_long_mode(title_label, LV_LABEL_LONG_DOT);
    lv_obj_set_height(title_label, lv_font_get_line_height(title_font));
    lv_obj_set_style_max_width(title_label, lv_display_get_horizontal_resolution(NULL)
                               - 2 * UI_NAV_CORNER_INSET - clock_w - 8, 0);
    lv_obj_align(title_label, LV_ALIGN_BOTTOM_LEFT, nav_inset, nav_bottom);

    lv_obj_t *clock_label = lv_label_create(nav);
    lv_obj_set_style_text_font(clock_label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(clock_label, UI_COLOR_TEXT_SECONDARY, 0);
    /* Bottom-aligned too, nudged so its baseline meets the bigger title's. */
    lv_obj_align(clock_label, LV_ALIGN_BOTTOM_RIGHT, -nav_inset,
                 nav_bottom - (title_font->base_line - lv_font_montserrat_20.base_line));
    ui_app_page_clock_update(clock_label);
    lv_timer_t *clock_timer = lv_timer_create(ui_app_page_clock_timer_cb, 1000, clock_label);
    lv_obj_add_event_cb(clock_label, ui_app_page_clock_delete_cb, LV_EVENT_DELETE, clock_timer);
#endif

    /* Divider line under nav */
    lv_obj_t *div_line = lv_obj_create(page);
    lv_obj_set_size(div_line, LV_PCT(100), 1);
    lv_obj_set_style_bg_color(div_line, UI_COLOR_DIVIDER, 0);
    lv_obj_set_style_bg_opa(div_line, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(div_line, 0, 0);
    lv_obj_set_style_radius(div_line, 0, 0);
    lv_obj_align_to(div_line, nav, LV_ALIGN_OUT_BOTTOM_MID, 0, 0);

    /* Touch devices use edge swipe navigation instead of a bottom button. */
    int bottom_bar_h = 0;



    /* Scrollable content area */
    int content_h = lv_display_get_vertical_resolution(NULL) - (UI_APP_NAV_H + 1) - bottom_bar_h;
    lv_obj_t *content = lv_obj_create(page);
    lv_obj_set_size(content, LV_PCT(100), content_h);
    lv_obj_set_style_bg_opa(content, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(content, 0, 0);
    lv_obj_set_style_radius(content, 0, 0);
    lv_obj_set_style_pad_hor(content, UI_APP_PAD_HOR, 0);
    lv_obj_set_style_pad_ver(content, 8, 0);
    lv_obj_set_style_pad_row(content, FACTORY_WATCH_UI ? 12 : 8, 0);
    lv_obj_set_style_bg_color(content, UI_COLOR_ACCENT, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(content, LV_OPA_60, LV_PART_SCROLLBAR);
    lv_obj_set_style_width(content, 3, LV_PART_SCROLLBAR);
    lv_obj_set_style_radius(content, 2, LV_PART_SCROLLBAR);
    lv_obj_set_flex_flow(content, LV_FLEX_FLOW_COLUMN);
    lv_obj_align(content, LV_ALIGN_TOP_MID, 0, UI_APP_NAV_H + 1);

    /* Store root page reference in content's user_data for proper cleanup */
    lv_obj_set_user_data(content, page);
    if (hw_get_nav_auto_hide_enabled()) {
        ui_app_page_enable_nav_auto_hide(content, 3000);
    }
    ui_enable_page_back(page, back_btn);

    return content;
}

void ui_enable_page_back(lv_obj_t *page, lv_obj_t *back_btn)
{
#if FACTORY_HAS_TOUCH_INPUT
    lv_obj_add_flag(back_btn, LV_OBJ_FLAG_HIDDEN);
#endif
    ui_enable_edge_swipe_back(page, back_btn);
#if defined(ARDUINO_T_LORA_PAGER)
    ui_app_page_enable_keyboard_navigation(page, back_btn);
#endif
}

const char *ui_app_title(void)
{
    const AppDescription *app = ui_app_host().current_app();
    return app ? app->name : "";
}

lv_obj_t *ui_create_main_page(lv_obj_t *parent, lv_event_cb_t back_cb)
{
    return ui_create_app_page(parent, ui_app_title(), back_cb);
}

void ui_destroy_app_page(lv_obj_t *content)
{
    if (!content) return;
    lv_group_t *group = lv_group_get_default();
    if (group) {
        lv_group_remove_all_objs(group);
        lv_group_set_editing(group, false);
    }
    /* The root page is stored in content's user_data */
    lv_obj_t *root = (lv_obj_t *)lv_obj_get_user_data(content);
    if (root) {
        ui_nav_auto_hide_t *state = (ui_nav_auto_hide_t *)lv_obj_get_user_data(root);
        if (state) {
            lv_obj_remove_event_cb_with_user_data(root, ui_app_page_nav_delete_cb, state);
            ui_app_page_nav_release(state);
        }
        lv_obj_delete(root);
    }
}

void ui_app_page_enable_nav_auto_hide(lv_obj_t *content, uint32_t timeout_ms)
{
    if (!content) return;

    lv_obj_t *root = (lv_obj_t *)lv_obj_get_user_data(content);
    if (!root || lv_obj_get_child_count(root) < 3) return;

    ui_nav_auto_hide_t *state = (ui_nav_auto_hide_t *)lv_obj_get_user_data(root);
    if (state) {
        state->timeout_ms = timeout_ms;
        state->enabled = true;
        if (state->timer) {
            lv_timer_set_period(state->timer, timeout_ms);
            lv_timer_reset(state->timer);
            lv_timer_resume(state->timer);
        }
        return;
    }

    state = (ui_nav_auto_hide_t *)lv_malloc_zeroed(sizeof(ui_nav_auto_hide_t));
    if (!state) return;

    state->root = root;
    state->content = content;
    state->nav = lv_obj_get_child(root, 0);
    state->divider = lv_obj_get_child(root, 1);
    state->timeout_ms = timeout_ms;
    state->enabled = true;

    state->timer = lv_timer_create(ui_app_page_nav_auto_hide_timer_cb, timeout_ms, state);
    if (!state->timer) {
        lv_free(state);
        return;
    }

    lv_obj_set_user_data(root, state);
    lv_obj_add_event_cb(root, ui_app_page_nav_delete_cb, LV_EVENT_DELETE, state);
    lv_obj_add_event_cb(content, ui_app_page_nav_child_created_cb, LV_EVENT_CHILD_CREATED, state);
    lv_obj_add_event_cb(content, ui_app_page_nav_activity_cb, LV_EVENT_PRESSED, state);
    lv_obj_add_event_cb(content, ui_app_page_nav_activity_cb, LV_EVENT_SCROLL, state);
    lv_obj_add_event_cb(content, ui_app_page_nav_activity_cb, LV_EVENT_GESTURE, state);
    lv_obj_add_event_cb(content, ui_app_page_nav_activity_cb, LV_EVENT_KEY, state);
    lv_obj_tree_walk(content, ui_app_page_nav_bubble_walk_cb, state);
    lv_timer_reset(state->timer);
}

void ui_app_page_disable_nav_auto_hide(lv_obj_t *content)
{
    if (!content) return;

    lv_obj_t *root = (lv_obj_t *)lv_obj_get_user_data(content);
    if (!root) return;

    ui_nav_auto_hide_t *state = (ui_nav_auto_hide_t *)lv_obj_get_user_data(root);
    if (!state) return;

    state->enabled = false;
    ui_app_page_nav_set_hidden(state, false);
    if (state->timer) {
        lv_timer_pause(state->timer);
    }
}

/* Status bar */
static struct {
    lv_obj_t *cont;
    lv_obj_t *time_label;
    lv_obj_t *batt_label;
    lv_obj_t *wifi_icon;
    lv_obj_t *bt_icon;
} status_bar = {NULL};

lv_obj_t *ui_create_status_bar(lv_obj_t *parent)
{
    lv_obj_t *bar = lv_obj_create(parent);
    lv_obj_set_size(bar, LV_PCT(100), 20);
    lv_obj_set_style_bg_color(bar, UI_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(bar, 0, 0);
    lv_obj_set_style_radius(bar, 0, 0);
    lv_obj_remove_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
    /* Push down on round screens to avoid corner clipping */
    int bar_y = 0;
#if defined(ARDUINO_T_WATCH_S3_ULTRA)
    bar_y = 8;
#endif
    lv_obj_align(bar, LV_ALIGN_TOP_MID, 0, bar_y);

    /* Battery — left edge */
    status_bar.batt_label = lv_label_create(bar);
    lv_label_set_text(status_bar.batt_label, LV_SYMBOL_BATTERY_FULL " --%");
    lv_obj_set_style_text_color(status_bar.batt_label, UI_COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(status_bar.batt_label, &lv_font_montserrat_12, 0);
    lv_obj_align(status_bar.batt_label, LV_ALIGN_LEFT_MID, 6, 0);

    /* Time — dead center */
    status_bar.time_label = lv_label_create(bar);
    lv_label_set_text(status_bar.time_label, "--:--");
    lv_obj_set_style_text_color(status_bar.time_label, UI_COLOR_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_font(status_bar.time_label, is_screen_small() ? &lv_font_montserrat_12 : &lv_font_montserrat_16, 0);
    lv_obj_align(status_bar.time_label, LV_ALIGN_CENTER, 0, 0);

    /* WiFi — right edge */
    status_bar.wifi_icon = lv_label_create(bar);
    lv_label_set_text(status_bar.wifi_icon, LV_SYMBOL_WIFI);
    lv_obj_set_style_text_color(status_bar.wifi_icon, UI_COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(status_bar.wifi_icon, &lv_font_montserrat_12, 0);
    lv_obj_align(status_bar.wifi_icon, LV_ALIGN_RIGHT_MID, -6, 0);

    status_bar.cont = bar;
    return bar;
}

void ui_status_bar_update(void)
{
    if (!status_bar.time_label) return;

    struct tm timeinfo;
    hw_get_date_time(timeinfo);
    lv_label_set_text_fmt(status_bar.time_label, "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);

    monitor_params_t params;
    hw_get_monitor_params(params);
    if (params.charging) {
        lv_label_set_text(status_bar.batt_label, LV_SYMBOL_CHARGE);
        lv_obj_set_style_text_color(status_bar.batt_label, UI_COLOR_ACCENT, 0);
    } else {
        const char *batt_sym = LV_SYMBOL_BATTERY_FULL;
        if (params.battery_percent < 20) batt_sym = LV_SYMBOL_BATTERY_EMPTY;
        else if (params.battery_percent < 50) batt_sym = LV_SYMBOL_BATTERY_2;
        else if (params.battery_percent < 80) batt_sym = LV_SYMBOL_BATTERY_3;
        lv_label_set_text_fmt(status_bar.batt_label, "%s %d%%", batt_sym, params.battery_percent);
        lv_obj_set_style_text_color(status_bar.batt_label, UI_COLOR_TEXT_SECONDARY, 0);
    }

    bool wifi_on = hw_get_wifi_connected();
    lv_obj_set_style_text_color(status_bar.wifi_icon,
                                wifi_on ? UI_COLOR_ACCENT : UI_COLOR_TEXT_SECONDARY, 0);
}
