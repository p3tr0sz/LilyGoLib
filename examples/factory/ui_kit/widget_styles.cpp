#include "widget_styles.h"

#include "fonts.h"
#include "styles.h"
#include "theme.h"

WidgetStyles ui_widget_styles;

static constexpr int32_t NARROW_SCREEN = 320;       /* the words of a dropdown get the small font there */

static void shape_plain(lv_style_t *style, int32_t radius)
{
    lv_style_init(style);
    lv_style_set_bg_opa(style, LV_OPA_COVER);
    lv_style_set_radius(style, radius);
    lv_style_set_border_width(style, 0);
}

/* No radius: it would outrank the one that a pill or a round button has set for itself, and square it off while it is held. */
static void shape_pressed_button(lv_style_t *style)
{
    lv_style_init(style);
    lv_style_set_bg_opa(style, LV_OPA_COVER);
    lv_style_set_text_color(style, lv_color_white());
    lv_style_set_border_width(style, 0);
}

static void shape_dropdown(lv_style_t *style)
{
    shape_plain(style, 8);
    lv_style_set_border_width(style, 1);
    lv_style_set_text_color(style, UI_COLOR_TEXT_PRIMARY);
    if (lv_display_get_horizontal_resolution(nullptr) <= NARROW_SCREEN) lv_style_set_text_font(style, ui_caption_font());
}

static void shape_see_through(lv_style_t *style, int32_t padding)
{
    lv_style_init(style);
    lv_style_set_border_width(style, 0);
    lv_style_set_bg_opa(style, LV_OPA_TRANSP);
    lv_style_set_radius(style, 0);
    lv_style_set_pad_all(style, padding);
}

void ui_widget_styles_init()
{
    shape_plain(&ui_widget_styles.button, 8);
    shape_pressed_button(&ui_widget_styles.button_pressed);
    shape_plain(&ui_widget_styles.switch_off, LV_RADIUS_CIRCLE);
    shape_plain(&ui_widget_styles.switch_on, LV_RADIUS_CIRCLE);
    shape_plain(&ui_widget_styles.switch_knob, LV_RADIUS_CIRCLE);
    lv_style_set_bg_color(&ui_widget_styles.switch_knob, UI_COLOR_KNOB);
    shape_dropdown(&ui_widget_styles.dropdown);
    shape_see_through(&ui_widget_styles.list, 0);
    shape_see_through(&ui_widget_styles.menu_page, 8);
}

void ui_color_widget_styles()
{
    ui_style_as_card(&ui_widget_styles.button);
    lv_style_set_bg_color(&ui_widget_styles.button_pressed, UI_COLOR_ACCENT);
    lv_style_set_bg_color(&ui_widget_styles.switch_off, UI_COLOR_TRACK);
    lv_style_set_bg_color(&ui_widget_styles.switch_on, UI_COLOR_ACCENT);
    lv_style_set_bg_color(&ui_widget_styles.dropdown, UI_COLOR_CARD_BG);
    lv_style_set_border_color(&ui_widget_styles.dropdown, UI_COLOR_TRACK);
}
