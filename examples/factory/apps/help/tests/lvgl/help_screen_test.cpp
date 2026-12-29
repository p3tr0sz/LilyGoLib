#if defined(LVGL_HOST_TEST)
/**
 * @file  help_screen_test.cpp
 * @brief The page on real LVGL: which apps, in which order, with which words, and that a finger gets to the last one.
 */
#include "open_help.h"
#include "tools/host_test.h"
#include "ui_kit/tests/lvgl/board_of_test.h"
#include "ui_kit/theme.h"
#include "ui_kit/theme_look.h"

using namespace help;

static const Entries SOME_APPS = {
    { "Timer", "A countdown." },
    { "Alarm", "Rings — also in Kraków, at 7 °C." },
    { "Beacon", "A summary that is a good deal longer than one line of the screen of this watch, so that it has to go on below." },
};

TEST(help_shows_each_app_with_its_words_in_the_order_of_the_registry)
{
    OpenHelp open(SOME_APPS);
    EXPECT_TRUE(cards_on(open.app.page()) == SOME_APPS);
    EXPECT_FALSE(says_cut_off(open.app.page()));
}

TEST(help_does_not_show_an_app_that_this_watch_has_not)
{
    Installed installed({ SOME_APPS[0] });
    installed.add(SOME_APPS[1], [] { return false; });
    installed.add(SOME_APPS[2], [] { return true; });
    AppOnPage app;
    app.open(create_help_screen(installed.registry));
    EXPECT_TRUE(cards_on(app.page()) == (Entries{ SOME_APPS[0], SOME_APPS[2] }));
}

TEST(help_shows_one_app_and_as_many_as_a_watch_can_have)
{
    for (const size_t count : { size_t(1), AppRegistry::CAPACITY }) {
        OpenHelp open(many_apps(count));
        EXPECT_TRUE(cards_on(open.app.page()) == many_apps(count));
    }
}

/* All of it is seen, inside its card. */
TEST(help_goes_on_below_with_a_long_summary)
{
    OpenHelp open(SOME_APPS);
    lv_obj_update_layout(open.app.page());
    lv_obj_t *const card = open.card(2), *const summary = lv_obj_get_child(card, 1);
    const int32_t line = lv_font_get_line_height(lv_obj_get_style_text_font(summary, LV_PART_MAIN));
    EXPECT_TRUE(lv_obj_get_height(summary) >= 2 * line);
    EXPECT_FALSE(ends_in_dots(summary));
    lv_area_t inner, outer;
    lv_obj_get_coords(summary, &inner);
    lv_obj_get_coords(card, &outer);
    EXPECT_TRUE(inner.x2 <= outer.x2 && inner.y2 <= outer.y2);
}

TEST(help_has_the_cards_of_the_theme_and_follows_it)
{
    const ThemeColors before = { ui_active_accent, ui_active_accent_dim, ui_active_card_bg, ui_active_track };
    OpenHelp open(SOME_APPS);
    const auto has_color = [&open](uint32_t color) {
        return lv_color_eq(lv_obj_get_style_bg_color(open.card(0), LV_PART_MAIN), lv_color_hex(color));
    };
    EXPECT_TRUE(has_color(before.card_bg));
    ui_set_theme_colors({ before.accent, before.accent_dim, 0x123456, before.track });
    ui_refresh_theme();
    EXPECT_TRUE(has_color(0x123456));
    ui_set_theme_colors(before);
    ui_refresh_theme();
}

TEST(help_makes_the_name_stand_out)
{
    OpenHelp open(SOME_APPS);
    lv_obj_t *const name = lv_obj_get_child(open.card(0), 0), *const summary = lv_obj_get_child(open.card(0), 1);
    EXPECT_TRUE(lv_color_eq(lv_obj_get_style_text_color(name, LV_PART_MAIN), UI_COLOR_TEXT_PRIMARY));
    EXPECT_TRUE(lv_color_eq(lv_obj_get_style_text_color(summary, LV_PART_MAIN), UI_COLOR_TEXT_SECONDARY));
    EXPECT_TRUE(lv_font_get_line_height(lv_obj_get_style_text_font(name, LV_PART_MAIN))
                > lv_font_get_line_height(lv_obj_get_style_text_font(summary, LV_PART_MAIN)));
}

/* On the real page, as the watch is worn. A finger that starts on a card scrolls the page and nothing inside it. */
TEST(help_scrolls_as_one_page_to_the_last_app)
{
    const OnBoard on_its_side(Board::UltraOnItsSide);
    ScriptedScreen &screen = ScriptedScreen::get();
    const Installed installed(many_apps(42));
    lv_obj_t *const content = ui_create_app_page(lv_screen_active(), "Help", [](lv_event_t *) {});
    std::unique_ptr<AppScreen> app = create_help_screen(installed.registry);
    app->build(content);
    screen.run(50);
    EXPECT_EQ(lv_obj_get_scroll_y(content), 0);
    const int32_t x = lv_display_get_horizontal_resolution(nullptr) / 2, y = lv_display_get_vertical_resolution(nullptr) - 40;
    for (int swipes = 0; swipes < 60 && lv_obj_get_scroll_bottom(content) > 0; swipes++) {
        screen.press(screen.finger, x, y);
        screen.slide(screen.finger, 0, -250, 300);
        screen.lift(screen.finger);
        screen.run(1500);
    }
    EXPECT_EQ(lv_obj_get_scroll_bottom(content), 0);
    EXPECT_TRUE(lv_obj_is_visible(lv_obj_get_child(content, -1)));
    for (uint32_t i = 0; i < lv_obj_get_child_count(content); i++) EXPECT_FALSE(lv_obj_has_flag(lv_obj_get_child(content, i), LV_OBJ_FLAG_SCROLLABLE));
    app.reset();
    ui_destroy_app_page(content);
}
#endif /* LVGL_HOST_TEST */
