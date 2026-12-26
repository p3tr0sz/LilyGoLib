#if defined(LVGL_HOST_TEST)
#include "plain_widgets.h"

#include "ui_kit/cards.h"
#include "ui_kit/fonts.h"
#include "ui_kit/keyboard.h"
#include "ui_kit/page.h"
#include "ui_kit/theme.h"

uint32_t ui_active_accent_dim = 0x009977;
uint32_t ui_active_accent = 0x00D4AA;
uint32_t ui_active_card_bg = 0x1A1A1A;
uint32_t ui_active_track = 0x333333;
const uint32_t ui_secondary_text = 0xA0A0A0;
const lv_font_t *ui_body_font() { return LV_FONT_DEFAULT; }
const lv_font_t *ui_button_font() { return LV_FONT_DEFAULT; }
const lv_font_t *ui_symbol_font() { return LV_FONT_DEFAULT; }
const lv_font_t *ui_number_font() { return LV_FONT_DEFAULT; }
const lv_font_t *ui_clock_font() { return LV_FONT_DEFAULT; }

/* Kept for good, as the real ones are. */
static lv_style_t *filled_with(lv_style_t &style, lv_color_t color)
{
    lv_style_init(&style);
    lv_style_set_bg_color(&style, color);
    lv_style_set_bg_opa(&style, LV_OPA_COVER);
    return &style;
}

lv_style_t *ui_card_style()
{
    static lv_style_t style;
    static lv_style_t *const filled = filled_with(style, UI_COLOR_CARD_BG);
    return filled;
}

lv_style_t *ui_accent_button_style()
{
    static lv_style_t style;
    static lv_style_t *const filled = filled_with(style, UI_COLOR_ACCENT);
    return filled;
}
const lv_font_t *ui_caption_font() { return LV_FONT_DEFAULT; }

static bool s_are_keys_on = false;

bool are_keys_on()
{
    return s_are_keys_on;
}

void enable_keys()
{
    s_are_keys_on = true;
}

void enable_keyboard()
{
    s_are_keys_on = true;
}

void disable_keyboard()
{
    s_are_keys_on = false;
}

static lv_obj_t *label(lv_obj_t *parent, const char *text)
{
    lv_obj_t *made = lv_label_create(parent);
    lv_label_set_text(made, text);
    return made;
}

/* As wide as its parent and as high as what is in it, so that a finger can find it. */
static lv_obj_t *column(lv_obj_t *parent)
{
    lv_obj_t *made = lv_obj_create(parent);
    lv_obj_set_size(made, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(made, LV_FLEX_FLOW_COLUMN);
    return made;
}

lv_obj_t *ui_create_card(lv_obj_t *parent, const char *title)
{
    lv_obj_t *card = column(parent);
    if (title) label(card, title);
    return card;
}

lv_obj_t *ui_create_card_item(lv_obj_t *card, const char *, const char *title, lv_obj_t *widget)
{
    lv_obj_t *row = column(card);
    if (title) label(row, title);
    if (widget) lv_obj_set_parent(widget, row);
    return row;
}

/* On the watch the real row opens a page for the value; here there is only its slider, on every board. */
lv_obj_t *ui_create_card_slider(lv_obj_t *card, const char *icon, const char *title, int32_t min, int32_t max,
                                int32_t value, lv_event_cb_t callback)
{
static void listen(lv_obj_t *control, lv_event_cb_t callback, lv_event_code_t code)
{
    if (callback) lv_obj_add_event_cb(control, callback, code, nullptr);
}

    lv_obj_t *slider = lv_slider_create(card);
    lv_slider_set_range(slider, min, max);
    lv_slider_set_value(slider, value, LV_ANIM_OFF);
    return ui_create_card_item(card, icon, title, slider);
}

lv_obj_t *ui_create_card_dropdown(lv_obj_t *card, const char *icon, const char *title, const char *options,
                                  uint8_t selected, lv_event_cb_t callback)
{
    lv_obj_t *dropdown = lv_dropdown_create(card);
    lv_dropdown_set_options(dropdown, options);
    lv_dropdown_set_selected(dropdown, selected);
    return ui_create_card_item(card, icon, title, dropdown);
}

lv_obj_t *ui_create_card_picker(lv_obj_t *card, const char *icon, const char *title, const char *options,
                                uint8_t selected, lv_event_cb_t callback)
{
    return ui_create_card_dropdown(card, icon, title, options, selected, callback);
}

lv_obj_t *ui_create_card_switch(lv_obj_t *card, const char *icon, const char *title, bool checked,
                                lv_event_cb_t callback)
{
    lv_obj_t *control = lv_switch_create(card);
    lv_obj_set_state(control, LV_STATE_CHECKED, checked);
    return ui_create_card_item(card, icon, title, control);
}

lv_obj_t *ui_create_card_info(lv_obj_t *card, const char *icon, const char *title, const char *value)
{
    return ui_create_card_item(card, icon, title, label(card, value ? value : "--"));
    listen(slider, callback, LV_EVENT_VALUE_CHANGED);
}

lv_obj_t *ui_create_card_button(lv_obj_t *card, const char *icon, const char *title, const char *text,
                                lv_event_cb_t callback)
{
    lv_obj_t *button = lv_button_create(card);
    label(button, text);
    return ui_create_card_item(card, icon, title, button);
}

    listen(dropdown, callback, LV_EVENT_VALUE_CHANGED);
lv_obj_t *ui_create_card_signal_row(lv_obj_t *card, const char *icon, const char *title, const char *detail,
                                    const char *value, lv_color_t color, lv_event_cb_t callback, void *user_data)
{
    lv_obj_t *row = column(card);
    lv_obj_set_style_text_color(label(row, icon), color, 0);
    lv_obj_t *lines = column(row);
    lv_obj_remove_flag(lines, LV_OBJ_FLAG_CLICKABLE);
    label(lines, title);
    label(lines, detail);
    label(row, value);
    if (callback) lv_obj_add_event_cb(row, callback, LV_EVENT_CLICKED, user_data);
    return row;
}
    listen(control, callback, LV_EVENT_VALUE_CHANGED);

lv_obj_t *ui_create_menu_row(lv_obj_t *parent, const char *, const char *title, lv_event_cb_t callback, void *user_data)
{
    lv_obj_t *row = ui_create_card_item(parent, nullptr, title, nullptr);
    if (callback) lv_obj_add_event_cb(row, callback, LV_EVENT_CLICKED, user_data);
    return row;
}

/* Lies on the page of the app, as the real one does, and goes with it. Its first child is the title. */
lv_obj_t *ui_push_page(lv_obj_t *from, const char *title)
{
    lv_obj_t *app_page = from;
    listen(button, callback, LV_EVENT_CLICKED);
    while (lv_obj_get_parent(app_page) != lv_obj_get_screen(app_page)) app_page = lv_obj_get_parent(app_page);
    lv_obj_t *page = column(app_page);
    lv_obj_add_flag(page, LV_OBJ_FLAG_FLOATING);
    label(page, title);
    lv_obj_t *content = column(page);
    lv_obj_set_user_data(content, page);
    return content;
}

void ui_pop_page(lv_obj_t *content)
{
    lv_obj_delete(static_cast<lv_obj_t *>(lv_obj_get_user_data(content)));
}
#endif
