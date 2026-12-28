#include "styles.h"

#include "card_sizes.h"
#include "theme.h"
#include "widget_styles.h"

ui_styles_t ui_styles;

static bool s_is_ready = false;
static CardLook s_card_look = CardLook::Flat;

lv_style_t *ui_card_style()
{
    ui_styles_init();
    return &ui_styles.card;
}

lv_style_t *ui_accent_button_style()
{
    ui_styles_init();
    return &ui_styles.accent_btn;
}

void ui_set_card_look(CardLook look) { s_card_look = look; }

/* Each part of a 0xRRGGBB colour, up to the most it can be. */
static uint32_t lighten(uint32_t color, uint8_t amount)
{
    uint32_t lighter = 0;
    for (int shift = 16; shift >= 0; shift -= 8) {
        lighter |= static_cast<uint32_t>(LV_MIN(((color >> shift) & 0xFF) + amount, 0xFF)) << shift;
    }
    return lighter;
}

/* Cheap to draw again, or scrolling lags: no gradient, which LVGL works out for each pixel in every frame, but one lighter
 * colour, and a small shadow, whose blur LVGL keeps (LV_DRAW_SW_SHADOW_CACHE_SIZE in lv_conf.h). The border gives the edge
 * that the gradient would. */
static void lift(lv_style_t *style)
{
    lv_style_set_bg_color(style, lv_color_hex(lighten(ui_active_card_bg, 16)));
    lv_style_set_shadow_width(style, 10);
    lv_style_set_shadow_color(style, lv_color_black());
    lv_style_set_shadow_opa(style, LV_OPA_40);
    lv_style_set_shadow_offset_y(style, 4);
    lv_style_set_border_width(style, 1);
    lv_style_set_border_color(style, lv_color_hex(lighten(ui_active_card_bg, 34)));
    lv_style_set_border_opa(style, LV_OPA_60);
}

static void lay_flat(lv_style_t *style)
{
    lv_style_set_bg_color(style, UI_COLOR_CARD_BG);
    lv_style_set_shadow_width(style, 0);
    lv_style_set_shadow_opa(style, LV_OPA_TRANSP);
    lv_style_set_border_width(style, 0);
}

void ui_style_as_card(lv_style_t *style)
{
    if (s_card_look == CardLook::Lifted) lift(style);
    else lay_flat(style);
}

/* Only what changes with the theme. */
static void color_styles()
{
    ui_style_as_card(&ui_styles.card);
    lv_style_set_bg_color(&ui_styles.accent_btn, UI_COLOR_ACCENT);
    lv_style_set_border_color(&ui_styles.focus_glow, UI_COLOR_ACCENT);
    lv_style_set_shadow_color(&ui_styles.focus_glow, UI_COLOR_ACCENT);
    lv_style_set_text_color(&ui_styles.accent_text, UI_COLOR_ACCENT);
    lv_style_set_shadow_color(&ui_styles.accent_text, UI_COLOR_ACCENT);
    lv_style_set_shadow_color(&ui_styles.accent_shadow, UI_COLOR_ACCENT);
    lv_style_set_bg_color(&ui_styles.slider_track, UI_COLOR_TRACK);
}

static void shape_card()
{
    lv_style_init(&ui_styles.card);
    lv_style_set_bg_opa(&ui_styles.card, LV_OPA_COVER);
    lv_style_set_radius(&ui_styles.card, 16);
    lv_style_set_pad_all(&ui_styles.card, 12);
    lv_style_set_pad_hor(&ui_styles.card, ui_card_sizes().side_padding);
    lv_style_set_pad_row(&ui_styles.card, 0);
}

static void shape_focus()
{
    lv_style_init(&ui_styles.accent_focus_ring);
    lv_style_set_border_color(&ui_styles.accent_focus_ring, UI_COLOR_ACCENT_FOCUS_BORDER);
    lv_style_set_border_width(&ui_styles.accent_focus_ring, 2);
    lv_style_set_border_opa(&ui_styles.accent_focus_ring, LV_OPA_COVER);
    lv_style_set_outline_color(&ui_styles.accent_focus_ring, UI_COLOR_ACCENT_FOCUS_OUTLINE);
    lv_style_set_outline_width(&ui_styles.accent_focus_ring, 1);
    lv_style_set_outline_opa(&ui_styles.accent_focus_ring, LV_OPA_60);
    lv_style_set_outline_pad(&ui_styles.accent_focus_ring, 1);

    lv_style_init(&ui_styles.focus_glow);
    lv_style_set_border_width(&ui_styles.focus_glow, 2);
    lv_style_set_border_opa(&ui_styles.focus_glow, LV_OPA_COVER);
    lv_style_set_shadow_width(&ui_styles.focus_glow, 12);
    lv_style_set_shadow_opa(&ui_styles.focus_glow, LV_OPA_30);
}

static void shape_accents()
{
    lv_style_init(&ui_styles.accent_btn);
    lv_style_set_bg_opa(&ui_styles.accent_btn, LV_OPA_COVER);
    lv_style_set_radius(&ui_styles.accent_btn, 8);
    lv_style_set_text_color(&ui_styles.accent_btn, lv_color_white());
    lv_style_set_border_width(&ui_styles.accent_btn, 0);
    lv_style_init(&ui_styles.accent_text);
    lv_style_init(&ui_styles.accent_shadow);
}

static void shape_slider()
{
    lv_style_init(&ui_styles.slider_track);
    lv_style_set_bg_opa(&ui_styles.slider_track, LV_OPA_COVER);
    lv_style_set_radius(&ui_styles.slider_track, 4);
    lv_style_set_height(&ui_styles.slider_track, 6);

    lv_style_init(&ui_styles.slider_knob);
    lv_style_set_bg_color(&ui_styles.slider_knob, UI_COLOR_KNOB);
    lv_style_set_bg_opa(&ui_styles.slider_knob, LV_OPA_COVER);
    lv_style_set_radius(&ui_styles.slider_knob, LV_RADIUS_CIRCLE);
    lv_style_set_pad_all(&ui_styles.slider_knob, 4);
}

void ui_styles_init(void)
{
    if (s_is_ready) return;
    s_is_ready = true;
    shape_card();
    shape_focus();
    shape_accents();
    shape_slider();
    ui_widget_styles_init();
    ui_styles_refresh();
}

void ui_styles_refresh(void)
{
    ui_styles_init();
    color_styles();
    ui_color_widget_styles();
}

void ui_add_accent_focus_style(lv_obj_t *obj)
{
    if (!obj) return;
    ui_styles_init();
    lv_obj_add_style(obj, &ui_styles.accent_focus_ring, LV_STATE_FOCUSED);
    lv_obj_add_style(obj, &ui_styles.accent_focus_ring, LV_STATE_FOCUS_KEY);
}
