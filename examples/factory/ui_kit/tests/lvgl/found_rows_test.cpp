#if defined(LVGL_HOST_TEST)
/**
 * @file  found_rows_test.cpp
 * @brief Rows without a control: something that was found, with its signal, and a place in a menu.
 */
#include "card_on_page.h"
#include "tools/host_test.h"
#include "ui_kit/fonts.h"
#include "ui_kit/theme.h"

namespace {

const char *s_tapped = "";
void tapped_cb(lv_event_t *event) { s_tapped = static_cast<const char *>(lv_event_get_user_data(event)); }
char s_lamp[] = "lamp";

lv_obj_t *add_lamp(CardOnPage &on, const char *title, const char *detail)
{
    return ui_create_card_signal_row(on.card, LV_SYMBOL_BLUETOOTH, title, detail, "-52 dBm", UI_COLOR_WARNING, tapped_cb, s_lamp);
}

}   // namespace

TEST(signal_row_has_an_icon_two_lines_and_the_value)
{
    for (const Board board : ALL_BOARDS) {
        CardOnPage on(board);
        lv_obj_t *const row = add_lamp(on, "Lamp", "seen 4s ago");
        lv_obj_t *const icon = lv_obj_get_child(row, 0), *const lines = lv_obj_get_child(row, 1), *const value = lv_obj_get_child(row, 2);
        EXPECT_EQ(lv_obj_get_child_count(row), 3u);
        EXPECT_STREQ(lv_label_get_text(icon), LV_SYMBOL_BLUETOOTH);
        EXPECT_STREQ(lv_label_get_text(value), "-52 dBm");
        EXPECT_TRUE(lv_color_eq(ink_on(icon), UI_COLOR_WARNING) && lv_color_eq(ink_on(value), UI_COLOR_WARNING));
        lv_obj_t *const name = lv_obj_get_child(lines, 0), *const detail = lv_obj_get_child(lines, 1);
        EXPECT_EQ(whole_text(name), "Lamp");
        EXPECT_EQ(whole_text(detail), "seen 4s ago");
        EXPECT_TRUE(font_of(detail) == ui_caption_font() && lv_color_eq(ink_on(detail), UI_COLOR_TEXT_SECONDARY));
        EXPECT_TRUE(on.place_of(name).y2 < on.place_of(detail).y1);
        EXPECT_TRUE(on.place_of(value).x2 <= on.place_of(row).x2);
    }
}

TEST(signal_row_goes_on_with_a_long_name_in_the_next_line)
{
    CardOnPage on;
    lv_obj_t *const row = add_lamp(on, "A lamp with a name that is much too long", "seen 4s ago");
    lv_obj_t *const name = lv_obj_get_child(lv_obj_get_child(row, 1), 0);
    EXPECT_TRUE(on.place_of(name).x2 < on.place_of(lv_obj_get_child(row, 2)).x1);
    EXPECT_FALSE(ends_in_dots(name));
    EXPECT_TRUE(on.place_of(name).y2 < on.place_of(lv_obj_get_child(lv_obj_get_child(row, 1), 1)).y1);
    const lv_area_t place = on.place_of(row);
    EXPECT_TRUE(lv_area_get_height(&place) > 88);
}

TEST(signal_row_may_do_without_icon_detail_and_value)
{
    CardOnPage on;
    lv_obj_t *const row = ui_create_card_signal_row(on.card, nullptr, nullptr, "", nullptr, UI_COLOR_ACCENT, nullptr, nullptr);
    EXPECT_EQ(lv_obj_get_child_count(row), 1u);
    EXPECT_EQ(lv_obj_get_child_count(lv_obj_get_child(row, 0)), 1u);
    on.tap(row);
}

TEST(signal_row_tells_who_was_tapped_wherever_the_finger_is)
{
    CardOnPage on;
    lv_obj_t *const row = add_lamp(on, "Lamp", "seen 4s ago");
    for (lv_obj_t *place : { lv_obj_get_child(row, 0), lv_obj_get_child(lv_obj_get_child(row, 1), 1), lv_obj_get_child(row, 2) }) {
        s_tapped = "";
        on.tap(place);
        EXPECT_STREQ(s_tapped, "lamp");
    }
}

TEST(menu_row_has_its_icon_on_a_disc_in_the_accent)
{
    CardOnPage on;
    s_tapped = "";
    lv_obj_t *const row = ui_create_menu_row(on.page, LV_SYMBOL_SETTINGS, "Options", tapped_cb, s_lamp);
    lv_obj_t *const disc = lv_obj_get_child(row, 0);
    EXPECT_STREQ(lv_label_get_text(lv_obj_get_child(disc, 0)), LV_SYMBOL_SETTINGS);
    EXPECT_TRUE(lv_color_eq(lv_obj_get_style_bg_color(disc, LV_PART_MAIN), UI_COLOR_ACCENT));
    EXPECT_STREQ(lv_label_get_text(lv_obj_get_child(row, 1)), "Options");
    on.tap(disc);
    EXPECT_STREQ(s_tapped, "lamp");
    EXPECT_EQ(lv_obj_get_child_count(ui_create_menu_row(on.page, nullptr, "Options", nullptr, nullptr)), 1u);
}

TEST(action_row_has_its_icon_in_a_colour_of_its_own_and_its_words_where_a_menu_row_has_them)
{
    CardOnPage on;
    lv_obj_t *const row = ui_create_action_row(on.page, LV_SYMBOL_PAUSE, UI_COLOR_SLEEP, "Sleep");
    lv_obj_t *const menu_row = ui_create_menu_row(on.page, LV_SYMBOL_SETTINGS, "Options", nullptr, nullptr);
    lv_obj_update_layout(on.page);
    lv_obj_t *const icon = lv_obj_get_child(row, 0), *const words = lv_obj_get_child(row, 1);
    EXPECT_STREQ(lv_label_get_text(icon), LV_SYMBOL_PAUSE);
    EXPECT_TRUE(lv_color_eq(lv_obj_get_style_text_color(icon, LV_PART_MAIN), UI_COLOR_SLEEP));
    EXPECT_STREQ(lv_label_get_text(words), "Sleep");
    EXPECT_EQ(lv_obj_get_x(words), lv_obj_get_x(lv_obj_get_child(menu_row, 1)));
}
#endif /* LVGL_HOST_TEST */
