#include "ui_kit_wiring.h"

#include "ui_define.h"
#include "shell/feedback_wiring.h"

LV_FONT_DECLARE(font_alibaba_100);

static UiFonts fonts_of_the_board()
{
    UiFonts fonts;
    fonts.caption = UI_FONT_CAPTION;
    fonts.body = UI_FONT_BODY;
#if FACTORY_WATCH_UI
    fonts.message_title = fonts.message = UI_FONT_BODY;
#else
    fonts.message_title = &lv_font_montserrat_18;
    fonts.message = &lv_font_montserrat_14;
#endif
    fonts.button = &lv_font_montserrat_24;
    fonts.symbol = &lv_font_montserrat_32;
    fonts.number = &lv_font_montserrat_48;
    fonts.clock = &font_alibaba_100;
    return fonts;
}

void ui_kit_connect()
{
    ui_feedback_connect();
    ui_set_fonts(fonts_of_the_board());
}
