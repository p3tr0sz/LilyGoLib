/**
 * @file  dark_display_wiring.cpp
 * @brief See dark_display_wiring.h.
 */
#include "dark_display_wiring.h"

#include "shell/sim_black_screen.h"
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

#ifndef ARDUINO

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
