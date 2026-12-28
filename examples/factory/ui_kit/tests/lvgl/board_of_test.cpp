#if defined(LVGL_HOST_TEST)
#include "board_of_test.h"

#include "scripted_screen.h"
#include "ui_kit/fonts.h"
#include "ui_kit/theme.h"
#include "ui_kit/theme_look.h"

static UiFonts fonts_of(Board board)
{
    UiFonts fonts;
    fonts.button = &lv_font_montserrat_24;
    fonts.symbol = &lv_font_montserrat_32;
    fonts.number = fonts.clock = &lv_font_montserrat_48;
    if (board == Board::S3 || board == Board::Pager) {
        fonts.caption = &lv_font_montserrat_12;
        fonts.body = board == Board::S3 ? &lv_font_montserrat_12 : &lv_font_montserrat_16;
        fonts.message_title = &lv_font_montserrat_18;
        fonts.message = &lv_font_montserrat_14;
    } else {
        fonts.caption = &lv_font_montserrat_22;
        fonts.body = fonts.message_title = fonts.message = &lv_font_montserrat_28;
    }
    return fonts;
}

static lv_point_t size_of(Board board)
{
    switch (board) {
        case Board::UltraOnItsSide: return { 502, 410 };
        case Board::S3: return { 240, 240 };
        case Board::Pager: return { 480, 222 };
        case Board::Ultra: break;
    }
    return { 410, 502 };
}

static void become(Board board)
{
    const lv_point_t size = size_of(board);
    lv_display_set_resolution(nullptr, size.x, size.y);
    ui_set_fonts(fonts_of(board));
}

void start_board_of_test()
{
    become(Board::Ultra);
    lv_theme_default_init(nullptr, UI_COLOR_BG, lv_palette_darken(LV_PALETTE_GREY, 3), true, ui_body_font());
    ui_install_theme();
}

OnBoard::OnBoard(Board board)
{
    ScriptedScreen::get();
    become(board);
}

OnBoard::~OnBoard() { become(Board::Ultra); }
#endif
