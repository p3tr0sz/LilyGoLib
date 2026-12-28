#if defined(LVGL_HOST_TEST)
/**
 * @file  theme_test.cpp
 * @brief The colours and fonts of the shared widgets, and that what is on the screen follows a change of them.
 */
#include "app_page.h"
#include "board_of_test.h"
#include "tools/host_test.h"
#include "ui_kit/cards.h"
#include "ui_kit/fonts.h"
#include "ui_kit/styles.h"
#include "ui_kit/theme.h"
#include "ui_kit/theme_look.h"

namespace {

constexpr ThemeColors MINT = { 0x00D4AA, 0x009977, 0x1A1A1A, 0x333333 }, OCEAN = { 0x0088FF, 0x0066CC, 0x1A1A2E, 0x333344 };

/* The theme of the other tests is back when it goes. */
struct ThemeChange {
    ThemeChange() { change_to(OCEAN, CardLook::Flat); }
    ~ThemeChange() { change_to(MINT, CardLook::Flat); }
    static void change_to(const ThemeColors &colors, CardLook look)
    {
        ui_set_theme_colors(colors);
        ui_set_card_look(look);
        ui_refresh_theme();
    }
};

uint32_t rgb(lv_color_t color) { return lv_color_to_u32(color) & 0xFFFFFF; }
uint32_t fill_of(lv_obj_t *widget, lv_part_t part = LV_PART_MAIN) { return rgb(lv_obj_get_style_bg_color(widget, part)); }

/* One of each kind that has a look of its own. */
struct OneOfEach : AppPage {
    lv_obj_t *card = lv_obj_create(content);
    lv_obj_t *slider = lv_slider_create(content);
    lv_obj_t *control = lv_switch_create(content);
    lv_obj_t *dropdown = lv_dropdown_create(content);

    OneOfEach()
    {
        lv_obj_add_style(card, ui_card_style(), 0);
        lv_obj_add_state(control, LV_STATE_CHECKED);
    }
    void expect_colors(const ThemeColors &colors)
    {
        for (lv_obj_t *widget : { card, button, dropdown }) EXPECT_EQ(fill_of(widget), colors.card_bg);
        EXPECT_EQ(fill_of(slider), colors.track);
        EXPECT_EQ(fill_of(slider, LV_PART_INDICATOR), colors.accent);
        EXPECT_EQ(fill_of(control), colors.track);
        screen.run(500);                            /* a switch takes its time to change its colour */
        EXPECT_EQ(fill_of(control, LV_PART_INDICATOR), colors.accent);
        lv_obj_add_state(button, LV_STATE_PRESSED);
        screen.run(500);
        EXPECT_EQ(fill_of(button), colors.accent);
        lv_obj_remove_state(button, LV_STATE_PRESSED);
        screen.run(500);
    }
};

}   // namespace

TEST(theme_colors_what_is_there_and_what_comes_later)
{
    OneOfEach before;
    before.expect_colors(MINT);
    const ThemeChange ocean;
    before.expect_colors(OCEAN);
    before.close([] {});
    OneOfEach().expect_colors(OCEAN);
}

TEST(theme_change_draws_every_widget_again)
{
    AppPage app;
    app.screen.run(100);
    int drawn = 0;
    lv_obj_add_event_cb(app.other_button, [](lv_event_t *event) { ++*static_cast<int *>(lv_event_get_user_data(event)); },
                        LV_EVENT_DRAW_MAIN, &drawn);
    app.screen.run(100);
    EXPECT_EQ(drawn, 0);
    const ThemeChange ocean;
    app.screen.run(100);
    EXPECT_TRUE(drawn > 0);
}

TEST(theme_change_colors_the_card_and_the_rows_of_an_open_page)
{
    AppPage app;
    lv_obj_t *const card = ui_create_card(app.content, "Sound");
    lv_obj_t *const row = ui_create_card_switch(card, LV_SYMBOL_BELL, "Vibrate", true, nullptr);
    const auto expect_colors = [&](const ThemeColors &colors) {
        app.screen.run(500);
        EXPECT_EQ(fill_of(card), colors.card_bg);
        EXPECT_EQ(fill_of(ui_row_control(row), LV_PART_INDICATOR), colors.accent);
        EXPECT_EQ(rgb(lv_obj_get_style_text_color(lv_obj_get_child(row, 0), LV_PART_MAIN)), colors.accent);
    };
    expect_colors(MINT);
    const ThemeChange ocean;
    expect_colors(OCEAN);
}

TEST(theme_of_an_app_changes_the_accent_only)
{
    const ThemeChange ocean;
    ui_set_accent(0xFF8A3D, 0xB2602A);
    ui_styles_refresh();
    OneOfEach().expect_colors({ 0xFF8A3D, 0xB2602A, OCEAN.card_bg, OCEAN.track });
}

TEST(back_arrow_of_an_open_page_takes_the_new_accent)
{
    AppPage app;
    const ThemeChange ocean;
    lv_obj_t *const arrow = lv_obj_get_child(back_button_of(app.page()), 0);
    EXPECT_EQ(rgb(lv_obj_get_style_text_color(arrow, LV_PART_MAIN)), OCEAN.accent);
}

TEST(card_stands_out_and_lies_flat_again)
{
    AppPage app;
    const ThemeChange back_to_mint;
    lv_obj_t *const card = lv_obj_create(app.content);
    lv_obj_add_style(card, ui_card_style(), 0);
    for (lv_obj_t *widget : { card, app.button }) {
        ThemeChange::change_to(OCEAN, CardLook::Lifted);
        EXPECT_EQ(lv_obj_get_style_shadow_width(widget, LV_PART_MAIN), 10);
        EXPECT_EQ(lv_obj_get_style_border_width(widget, LV_PART_MAIN), 1);
        EXPECT_EQ(fill_of(widget), 0x2A2A3Eu);              /* 0x1A1A2E, each part 16 lighter */
        ThemeChange::change_to(OCEAN, CardLook::Flat);
        EXPECT_EQ(lv_obj_get_style_shadow_width(widget, LV_PART_MAIN), 0);
        EXPECT_EQ(lv_obj_get_style_border_width(widget, LV_PART_MAIN), 0);
        EXPECT_EQ(fill_of(widget), OCEAN.card_bg);
    }
}

TEST(lifted_white_card_does_not_turn_dark)
{
    const ThemeChange back_to_mint;
    ThemeChange::change_to({ 0xFFFFFF, 0xCCCCCC, 0xFFF8F0, 0x555555 }, CardLook::Lifted);
    AppPage app;
    EXPECT_EQ(fill_of(app.button), 0xFFFFFFu);
}

TEST(round_button_stays_round_while_it_is_held)
{
    AppPage app;
    lv_obj_set_style_radius(app.button, LV_RADIUS_CIRCLE, 0);
    lv_obj_add_state(app.button, LV_STATE_PRESSED);
    EXPECT_EQ(lv_obj_get_style_radius(app.button, LV_PART_MAIN), LV_RADIUS_CIRCLE);
}

TEST(widget_with_the_focus_glows_in_the_accent)
{
    OneOfEach app;
    for (lv_obj_t *widget : { app.button, app.slider, app.control, app.dropdown, lv_textarea_create(app.content) }) {
        lv_obj_add_state(widget, LV_STATE_FOCUSED);
        app.screen.run(500);
        EXPECT_EQ(lv_obj_get_style_border_width(widget, LV_PART_MAIN), 2);
        EXPECT_EQ(rgb(lv_obj_get_style_border_color(widget, LV_PART_MAIN)), MINT.accent);
        EXPECT_EQ(rgb(lv_obj_get_style_shadow_color(widget, LV_PART_MAIN)), MINT.accent);
    }
    ui_add_accent_focus_style(app.button);
    EXPECT_EQ(rgb(lv_obj_get_style_border_color(app.button, LV_PART_MAIN)), rgb(UI_COLOR_ACCENT_FOCUS_BORDER));
}

/* LVGL would work one out for each of them in every repaint. */
TEST(label_and_picture_have_no_scrollbar)
{
    AppPage app;
    for (lv_obj_t *widget : { lv_label_create(app.content), lv_image_create(app.content) }) {
        EXPECT_EQ(lv_obj_get_scrollbar_mode(widget), LV_SCROLLBAR_MODE_OFF);
    }
    lv_obj_t *const list = lv_list_create(app.content);
    EXPECT_TRUE(lv_obj_get_scrollbar_mode(list) != LV_SCROLLBAR_MODE_OFF);
    EXPECT_EQ(lv_obj_get_style_bg_opa(list, LV_PART_MAIN), LV_OPA_TRANSP);
}

TEST(second_lines_are_lighter_on_the_watch)
{
    ScriptedScreen::get();
    EXPECT_EQ(rgb(UI_COLOR_TEXT_SECONDARY), 0xA0A0A0u);
    const OnBoard s3(Board::S3);
    EXPECT_EQ(rgb(UI_COLOR_TEXT_SECONDARY), 0x888888u);
}

TEST(font_is_the_one_that_the_board_gave_for_it)
{
    ScriptedScreen::get();
    static const lv_font_t font[12] = {};           /* nothing is drawn with them */
    const UiFonts fonts{ &font[0], &font[1], &font[2], &font[3], &font[4], &font[5],
                         &font[6], &font[7], &font[8], &font[9], &font[10], &font[11] };
    const OnBoard ultra_afterwards(Board::Ultra);
    ui_set_fonts(fonts);
    EXPECT_TRUE(ui_caption_font() == fonts.caption && ui_body_font() == fonts.body);
    EXPECT_TRUE(ui_message_title_font() == fonts.message_title && ui_message_font() == fonts.message);
    EXPECT_TRUE(ui_button_font() == fonts.button && ui_symbol_font() == fonts.symbol);
    EXPECT_TRUE(ui_number_font() == fonts.number && ui_clock_font() == fonts.clock);
    EXPECT_TRUE(ui_swipe_arrow_font() == fonts.swipe_arrow && ui_back_arrow_font() == fonts.back_arrow);
    EXPECT_TRUE(ui_title_font() == fonts.title && ui_title_time_font() == fonts.title_time);
}
#endif
