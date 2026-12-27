/**
 * @file  dark_display_wiring.cpp
 * @brief See dark_display_wiring.h.
 */
#include "dark_display_wiring.h"

#include "ui_define.h"
#include "ui_watch_shell.h"

#if FACTORY_WATCH_UI

namespace {

#ifdef ARDUINO

void fade_out() { hw_dec_brightness(0); }
void fade_in(uint8_t level) { hw_inc_brightness(level); }
void set_level(uint8_t level) { hw_set_disp_backlight(level); }

#else

lv_obj_t *s_black_screen = nullptr;
bool s_has_faded_in = false;

void fade_out()
{
    hw_dec_brightness(0);
    s_black_screen = sim_create_black_screen("Backlight off, app running (simulator) - click to wake");
}

void fade_in(uint8_t level)
{
    sim_remove_black_screen_of_dark_display();
    hw_inc_brightness(level);
    s_has_faded_in = true;
}

void set_level(uint8_t level)
{
    sim_remove_black_screen_of_dark_display();
    hw_set_disp_backlight(level);
    s_has_faded_in = false;
}

#endif

}   // namespace

/* Never destroyed, like the ring page: LVGL is gone before the statics go. */
DarkDisplay &dark_display()
{
    static DarkScreen &screen = *new DarkScreen(ui_app_host(), { fade_out, fade_in, set_level });
    static DarkDisplay display(screen);
    return display;
}

uint8_t dark_display_level_before()
{
    if (const uint8_t level = hw_get_disp_backlight()) return level;
    user_setting_params_t saved;
    hw_get_user_setting(saved);
    return saved.brightness_level;
}

#ifndef ARDUINO

lv_obj_t *sim_create_black_screen(const char *hint)
{
    lv_obj_t *black = lv_obj_create(lv_layer_top());
    lv_obj_set_size(black, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(black, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(black, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(black, 0, 0);
    lv_obj_set_style_radius(black, 0, 0);
    lv_obj_remove_flag(black, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *label = lv_label_create(black);
    lv_label_set_text(label, hint);
    lv_obj_set_style_text_color(label, lv_color_hex(0x333333), 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_14, 0);
    lv_obj_align(label, LV_ALIGN_BOTTOM_MID, 0, -12);
    return black;
}

void sim_remove_black_screen_of_dark_display()
{
    if (s_black_screen) lv_obj_delete(s_black_screen);
    s_black_screen = nullptr;
}

bool sim_has_dark_display_faded_in()
{
    return s_has_faded_in;
}

#endif

#endif /* FACTORY_WATCH_UI */
