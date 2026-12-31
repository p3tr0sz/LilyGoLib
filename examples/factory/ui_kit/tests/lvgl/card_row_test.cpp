#if defined(LVGL_HOST_TEST)
/**
 * @file  card_row_test.cpp
 * @brief What is in a row of a card, in which order and where, on the watch and on a small screen.
 */
#include "card_on_page.h"
#include "tools/host_test.h"
#include "ui_kit/fonts.h"
#include "ui_kit/text_size.h"
#include "ui_kit/theme.h"

namespace {

/* The size chosen in the settings; the usual one again when it goes. */
struct TextSize {
    explicit TextSize(uint8_t chosen) { ui_set_font_size_pref(chosen); }
    ~TextSize() { ui_set_font_size_pref(0); }
};

lv_obj_t *made_switch(CardOnPage &on) { return lv_switch_create(on.card); }

}   // namespace

TEST(card_has_its_title_above_the_rows_small_and_grey)
{
    CardOnPage on(Board::Ultra, "Sound");
    lv_obj_t *const title = find_text(on.card, "Sound"), *const row = ui_create_card_item(on.card, nullptr, "Volume", nullptr);
    EXPECT_TRUE(font_of(title) == ui_caption_font());
    EXPECT_TRUE(lv_color_eq(ink_on(title), UI_COLOR_TEXT_SECONDARY));
    EXPECT_TRUE(on.place_of(title).y2 < on.place_of(row).y1);
    EXPECT_FALSE(lv_obj_has_flag(on.card, LV_OBJ_FLAG_SCROLLABLE));
}

TEST(row_has_icon_title_and_last_its_control)
{
    for (const Board board : ALL_BOARDS) {
        CardOnPage on(board);
        lv_obj_t *const control = made_switch(on);
        lv_obj_t *const row = ui_create_card_item(on.card, LV_SYMBOL_BELL, "Vibrate", control);
        EXPECT_STREQ(lv_label_get_text(lv_obj_get_child(row, 0)), LV_SYMBOL_BELL);
        EXPECT_TRUE(lv_color_eq(ink_on(lv_obj_get_child(row, 0)), UI_COLOR_ACCENT));
        EXPECT_STREQ(lv_label_get_text(lv_obj_get_child(row, 1)), "Vibrate");
        EXPECT_TRUE(lv_color_eq(ink_on(lv_obj_get_child(row, 1)), UI_COLOR_TEXT_PRIMARY));
        EXPECT_TRUE(ui_row_control(row) == control && lv_obj_get_child(row, -1) == control);
        EXPECT_TRUE(on.place_of(lv_obj_get_child(row, 0)).x2 < on.place_of(lv_obj_get_child(row, 1)).x1);
        EXPECT_EQ(on.place_of(control).x2, on.place_of(row).x2 - lv_obj_get_style_pad_right(row, LV_PART_MAIN));
    }
}

TEST(row_returns_the_control_of_every_kind)
{
    for (const Board board : { Board::Ultra, Board::S3, Board::Pager }) {
        CardOnPage on(board);
        const auto has = [](lv_obj_t *row, const lv_obj_class_t &kind) { return lv_obj_check_type(ui_row_control(row), &kind); };
        EXPECT_TRUE(has(ui_create_card_slider(on.card, nullptr, "Slider", 0, 9, 1, nullptr), lv_slider_class));
        EXPECT_TRUE(has(ui_create_card_switch(on.card, nullptr, "Switch", true, nullptr), lv_switch_class));
        EXPECT_TRUE(has(ui_create_card_dropdown(on.card, nullptr, "Dropdown", "a\nb", 1, nullptr), lv_dropdown_class));
        EXPECT_TRUE(has(ui_create_card_picker(on.card, nullptr, "Picker", "a\nb", 1, nullptr), lv_dropdown_class));
        EXPECT_TRUE(has(ui_create_card_button(on.card, nullptr, "Button", "Go", nullptr), lv_button_class));
        EXPECT_TRUE(has(ui_create_card_info(on.card, nullptr, "Info", "value"), lv_label_class));
    }
}

TEST(row_takes_its_control_out_of_the_box_it_was_made_in)
{
    CardOnPage on;
    lv_obj_t *const control = lv_switch_create(lv_obj_create(on.card));
    lv_obj_t *const row = ui_create_card_item(on.card, nullptr, "Title", control);
    EXPECT_EQ(rows_of(on.card).size(), 1u);
    EXPECT_TRUE(lv_obj_get_parent(control) == row);
}

TEST(row_of_the_watch_is_as_high_as_a_finger_needs_it)
{
    CardOnPage on;
    EXPECT_EQ(lv_area_get_height(&(const lv_area_t &)on.place_of(ui_create_card_info(on.card, nullptr, "Title", "value"))), 88);
    lv_obj_t *const switched = ui_create_card_switch(on.card, LV_SYMBOL_BELL, "Title", false, nullptr);
    EXPECT_EQ(lv_area_get_height(&(const lv_area_t &)on.place_of(switched)), 88);
    CardOnPage small(Board::S3);
    const lv_area_t place = small.place_of(ui_create_card_info(small.card, nullptr, "Title", "value"));
    EXPECT_TRUE(lv_area_get_height(&place) < 40);
}

TEST(titles_of_the_watch_start_at_the_same_place_whatever_the_icon)
{
    CardOnPage on;
    int32_t start = -1;
    for (const char *icon : { LV_SYMBOL_BELL, LV_SYMBOL_BLUETOOTH, LV_SYMBOL_BATTERY_FULL, LV_SYMBOL_SETTINGS }) {
        const int32_t x = on.place_of(lv_obj_get_child(ui_create_card_item(on.card, icon, "Title", nullptr), 1)).x1;
        if (start < 0) start = x;
        EXPECT_EQ(x, start);
    }
}

TEST(icon_that_says_nothing_is_left_out_on_the_watch_only)
{
    for (const char *icon : { LV_SYMBOL_SETTINGS, LV_SYMBOL_LIST }) {
        CardOnPage watch;
        EXPECT_STREQ(lv_label_get_text(lv_obj_get_child(ui_create_card_item(watch.card, icon, "MAC", nullptr), 0)), " ");
    }
    CardOnPage board(Board::S3);
    lv_obj_t *const row = ui_create_card_item(board.card, LV_SYMBOL_SETTINGS, "MAC", nullptr);
    EXPECT_STREQ(lv_label_get_text(lv_obj_get_child(row, 0)), LV_SYMBOL_SETTINGS);
}

TEST(dropdown_of_a_small_screen_has_the_line_below_the_title)
{
    for (const Board board : { Board::S3, Board::Pager }) {
        CardOnPage on(board);
        lv_obj_t *const row = ui_create_card_dropdown(on.card, LV_SYMBOL_WIFI, "Channel", "1\n6", 0, nullptr);
        const lv_area_t dropdown = on.place_of(ui_row_control(row)), place = on.place_of(row);
        EXPECT_TRUE(dropdown.y1 > on.place_of(lv_obj_get_child(row, 1)).y2);
        EXPECT_EQ(dropdown.x1 - place.x1, lv_obj_get_style_pad_left(row, LV_PART_MAIN));
        EXPECT_EQ(place.x2 - dropdown.x2, lv_obj_get_style_pad_right(row, LV_PART_MAIN));
    }
}

TEST(title_that_is_too_long_leaves_room_for_the_control_and_is_whole_on_the_watch)
{
    for (const Board board : ALL_BOARDS) {
        CardOnPage on(board);
        lv_obj_t *const control = made_switch(on);
        lv_obj_t *const row = ui_create_card_item(on.card, nullptr, "A title that is much too long for one line of a row", control);
        lv_obj_t *const title = lv_obj_get_child(row, 0);
        EXPECT_TRUE(on.place_of(title).x2 < on.place_of(control).x1);
        EXPECT_TRUE(on.place_of(control).x2 <= on.place_of(row).x2);
        if (board == Board::Ultra || board == Board::UltraOnItsSide) {
            EXPECT_FALSE(ends_in_dots(title));
            EXPECT_TRUE(lv_obj_get_height(title) >= 2 * lv_font_get_line_height(lv_obj_get_style_text_font(title, LV_PART_MAIN)));
            EXPECT_TRUE(on.place_of(title).y2 < on.place_of(row).y2);
        }
    }
}

TEST(text_size_of_the_rows_is_the_one_chosen)
{
    const auto fonts_on = [](Board board, uint8_t chosen) {
        CardOnPage on(board);
        const TextSize size(chosen);
        lv_obj_t *const row = ui_create_card_info(on.card, nullptr, "Title", "value");
        EXPECT_TRUE(font_of(lv_obj_get_child(row, 0)) == font_of(ui_row_control(row)));
        return font_of(ui_row_control(row)) == ui_caption_font();
    };
    EXPECT_FALSE(fonts_on(Board::Ultra, 0));
    EXPECT_TRUE(fonts_on(Board::Ultra, 1));
    EXPECT_FALSE(fonts_on(Board::Ultra, 3));
    EXPECT_TRUE(fonts_on(Board::Pager, 0));
    EXPECT_FALSE(fonts_on(Board::Pager, 2));
}

TEST(value_that_fits_stands_right_of_its_title_and_a_long_one_below_it)
{
    CardOnPage on;
    lv_obj_t *const row = ui_create_card_info(on.card, LV_SYMBOL_WIFI, "Network", "Home");
    lv_obj_t *const title = lv_obj_get_child(row, 1), *const value = ui_row_control(row);
    on.screen.run(50);
    EXPECT_EQ(on.place_of(value).y1, on.place_of(title).y1);
    EXPECT_EQ(lv_obj_get_style_text_align(value, LV_PART_MAIN), LV_TEXT_ALIGN_RIGHT);
    EXPECT_TRUE(lv_color_eq(ink_on(value), UI_COLOR_TEXT_PRIMARY));
    lv_label_set_text(value, "A network with a very long name of its own");
    on.screen.run(50);
    EXPECT_TRUE(on.place_of(value).y1 > on.place_of(title).y2);
    EXPECT_EQ(on.place_of(value).x1, on.place_of(title).x1);
    EXPECT_TRUE(on.place_of(value).x2 <= on.place_of(row).x2 && on.place_of(value).y2 <= on.place_of(row).y2);
    lv_label_set_text(value, "Home");
    on.screen.run(50);
    EXPECT_EQ(on.place_of(value).y1, on.place_of(title).y1);
}

TEST(value_that_is_not_there_is_two_dashes)
{
    CardOnPage on;
    EXPECT_STREQ(lv_label_get_text(ui_row_control(ui_create_card_info(on.card, nullptr, "Title", nullptr))), "--");
}

/* An encoder goes to the control, or to the row when there is none. */
TEST(row_is_in_the_group_only_without_a_control_that_takes_the_focus)
{
    CardOnPage on(Board::Pager);
    lv_obj_t *const switched = ui_create_card_switch(on.card, nullptr, "Switch", false, nullptr);
    EXPECT_TRUE(lv_obj_get_group(switched) == nullptr);
    EXPECT_TRUE(lv_obj_get_group(ui_row_control(switched)) == on.screen.group);
    EXPECT_TRUE(lv_obj_get_group(ui_create_card_info(on.card, nullptr, "Info", "value")) == on.screen.group);
}

TEST(row_of_the_pager_has_a_line_around_it_while_it_has_the_focus)
{
    CardOnPage on(Board::Pager);
    lv_obj_t *const row = ui_create_card_info(on.card, nullptr, "Info", "value");
    lv_obj_t *const other = ui_create_card_info(on.card, nullptr, "Other", "value");
    const auto line_around = [&on](lv_obj_t *of) {
        on.screen.run(500);
        return lv_obj_get_style_border_width(of, LV_PART_MAIN);
    };
    lv_group_focus_obj(row);
    EXPECT_TRUE(line_around(row) == 1 && line_around(other) == 0);
    EXPECT_TRUE(lv_color_eq(lv_obj_get_style_border_color(row, LV_PART_MAIN), UI_COLOR_ACCENT));
    EXPECT_EQ(lv_obj_get_style_border_opa(row, LV_PART_MAIN), LV_OPA_60);
    lv_group_focus_obj(other);
    EXPECT_TRUE(line_around(row) == 0 && line_around(other) == 1);
}
#endif /* LVGL_HOST_TEST */
