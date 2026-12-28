#include "ui_kit_wiring.h"

#include "ui_define.h"
#include "shell/feedback_wiring.h"
#include "ui_kit/board_input.h"
#include "ui_kit/title_bar.h"
#include "ui_kit/value_row.h"

LV_FONT_DECLARE(font_alibaba_12);
LV_FONT_DECLARE(font_alibaba_24);
LV_FONT_DECLARE(font_alibaba_100);

static UiFonts fonts_of_the_board()
{
    UiFonts fonts;
    fonts.caption = UI_FONT_CAPTION;
    fonts.body = UI_FONT_BODY;
#if FACTORY_WATCH_UI
    fonts.message_title = fonts.message = UI_FONT_BODY;
    fonts.title = &font_alibaba_24;
    fonts.title_time = &lv_font_montserrat_20;
#else
    fonts.message_title = &lv_font_montserrat_18;
    fonts.message = &lv_font_montserrat_14;
    fonts.title = &font_alibaba_12;
    fonts.title_time = LV_FONT_DEFAULT;         /* never seen: the status bar has the time */
#endif
    fonts.button = &lv_font_montserrat_24;
    fonts.symbol = &lv_font_montserrat_32;
    fonts.number = &lv_font_montserrat_48;
    fonts.clock = &font_alibaba_100;
    fonts.back_arrow = &lv_font_montserrat_16;
#if FACTORY_HAS_TOUCH_INPUT && !FACTORY_WATCH_UI
    fonts.swipe_arrow = &lv_font_montserrat_22;
#else
    fonts.swipe_arrow = LV_FONT_DEFAULT;        /* never seen, and no other font in the firmware for it */
#endif
    return fonts;
}

static void turn_keys_off()
{
    if (hw_has_keyboard()) {
#if defined(ARDUINO_T_LORA_PAGER)
        if (hw_get_keyboard_navigation_enabled()) {
            hw_enable_keyboard();
            lv_indev_enable(lv_get_keyboard_indev(), true);
            return;
        }
#endif
        hw_disable_keyboard();
        lv_indev_enable(lv_get_keyboard_indev(), false);
    }
}

static void turn_keys_on()
{
    if (hw_has_keyboard()) {
        hw_enable_keyboard();
        hw_flush_keyboard();
        lv_indev_enable(lv_get_keyboard_indev(), true);
    }
}

static BoardInput input_of_the_board()
{
#ifdef USING_TOUCHPAD
    const bool has_touch = true;
#else
    const bool has_touch = false;
#endif
#if defined(ARDUINO_T_LORA_PAGER)
    bool (*const is_backspace_back)() = hw_get_keyboard_navigation_enabled;
#else
    bool (*const is_backspace_back)() = nullptr;
#endif
    return { has_touch, hw_has_keyboard, turn_keys_on, turn_keys_off, is_backspace_back };
}

void ui_kit_connect()
{
    ui_feedback_connect();
    ui_set_fonts(fonts_of_the_board());
    ui_set_board_input(input_of_the_board());
    ui_set_title_bar_source({ hw_get_date_time, hw_get_nav_auto_hide_enabled });
#if FACTORY_WATCH_UI
    ui_set_row_pages({ ui_open_picker_page, ui_open_text_page });
#endif
}
