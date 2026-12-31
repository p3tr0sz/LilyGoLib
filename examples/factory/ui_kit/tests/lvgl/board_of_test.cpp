#if defined(LVGL_HOST_TEST)
#include "board_of_test.h"

#include "scripted_screen.h"
#include "ui_kit/board_input.h"
#include "ui_kit/fonts.h"
#include "ui_kit/picker_page.h"
#include "ui_kit/theme.h"
#include "ui_kit/theme_look.h"
#include "ui_kit/value_row.h"

static UiFonts fonts_of(Board board)
{
    UiFonts fonts;
    fonts.symbol = &lv_font_montserrat_32;
    fonts.number = fonts.clock = &lv_font_montserrat_48;
    fonts.swipe_arrow = &lv_font_montserrat_22;
    fonts.back_arrow = &lv_font_montserrat_16;
    if (board == Board::S3 || board == Board::Pager) {
        fonts.button = &lv_font_montserrat_24;
        fonts.caption = &lv_font_montserrat_12;
        fonts.body = board == Board::S3 ? &lv_font_montserrat_12 : &lv_font_montserrat_16;
        fonts.message_title = &lv_font_montserrat_18;
        fonts.message = &lv_font_montserrat_14;
        fonts.title = fonts.title_time = &lv_font_montserrat_12;
    } else {
        fonts.caption = fonts.title_time = &lv_font_montserrat_24;
        fonts.body = fonts.message_title = fonts.message = &lv_font_montserrat_32;
        fonts.title = fonts.button = &lv_font_montserrat_28;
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

static bool s_has_keys = false, s_are_keys_on = false, s_is_backspace_back = true;
static FieldPage s_field_page;

bool are_keys_on() { return s_are_keys_on; }
void set_backspace_back(bool goes_back) { s_is_backspace_back = goes_back; }
const FieldPage &last_field_page() { return s_field_page; }

static void open_field_page(lv_obj_t *row, const char *title, lv_obj_t *field) { s_field_page = { row, title ? title : "", field }; }

static bool is_watch(Board board) { return board == Board::Ultra || board == Board::UltraOnItsSide; }

static void become(Board board)
{
    s_has_keys = board == Board::Pager;
    s_are_keys_on = false;
    s_is_backspace_back = true;
    BoardInput input = { board != Board::Pager, [] { return s_has_keys; }, [] { s_are_keys_on = true; }, [] { s_are_keys_on = false; }, nullptr };
    if (board == Board::Pager) input.is_backspace_back = [] { return s_is_backspace_back; };
    ui_set_board_input(input);
    ui_set_row_pages(is_watch(board) ? RowPages{ ui_open_picker_page, open_field_page } : RowPages{ nullptr, nullptr });
    const lv_point_t size = size_of(board);
    lv_display_set_resolution(nullptr, size.x, size.y);
    ui_set_fonts(fonts_of(board));
    lv_theme_default_init(nullptr, UI_COLOR_BG, lv_palette_darken(LV_PALETTE_GREY, 3), true, ui_body_font());
    ui_install_theme();     /* as when this board starts: what has no font of its own has the one of the body */
}

void start_board_of_test()
{
    become(Board::Ultra);
}

OnBoard::OnBoard(Board board)
{
    ScriptedScreen::get();
    become(board);
}

OnBoard::~OnBoard() { become(Board::Ultra); }
#endif
