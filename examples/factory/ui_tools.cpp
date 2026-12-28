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
#include "ui_kit/key_holder.h"
#include "ui_kit/message_view.h"
#include "ui_kit/screen_size.h"
#include "ui_kit/try_build.h"
#include "ui_kit/widget_life.h"

#include <new>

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

const char *ui_app_title(void)
{
    const AppDescription *app = ui_app_host().current_app();
    return app ? app->name : "";
}

lv_obj_t *ui_create_main_page(lv_obj_t *parent, lv_event_cb_t back_cb)
{
    return ui_create_app_page(parent, ui_app_title(), back_cb);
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
