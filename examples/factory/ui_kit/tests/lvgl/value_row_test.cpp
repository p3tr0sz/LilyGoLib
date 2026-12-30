#if defined(LVGL_HOST_TEST)
/**
 * @file  value_row_test.cpp
 * @brief Rows of the watch that show what was chosen or typed and open a page for it, and the page with the choices.
 */
#include "app_page.h"
#include "card_on_page.h"
#include "felt.h"
#include "tools/host_test.h"
#include "ui_kit/fonts.h"
#include "ui_kit/picker_page.h"
#include "ui_kit/theme.h"

namespace {

int s_told = 0;

/* A card on the page of an app, which its pages slide over. */
struct ChoosingApp : AppPage {
    lv_obj_t *card = ui_create_card(content, nullptr);

    ChoosingApp() { s_told = 0; }
    lv_obj_t *add_dropdown(const char *options, uint8_t chosen)
    {
        return ui_create_card_dropdown(card, LV_SYMBOL_WIFI, "Channel", options, chosen, [](lv_event_t *) { s_told++; });
    }
    void tap(lv_obj_t *widget)
    {
        lv_obj_scroll_to_view_recursive(widget, LV_ANIM_OFF);
        const lv_area_t place = CardOnPage::place_of(widget);
        screen.press(screen.finger, (place.x1 + place.x2) / 2, (place.y1 + place.y2) / 2);
        screen.lift(screen.finger);
    }
    void open(lv_obj_t *row)
    {
        tap(row);
        screen.run(SLIDE_MS);
    }
    lv_obj_t *page_on_top() { return lv_obj_get_child(page(), -1); }
    lv_obj_t *choice(const char *text) { return lv_obj_get_parent(find_text(page_on_top(), text)); }
    bool is_marked(const char *text) { return !lv_obj_has_flag(lv_obj_get_child(choice(text), -1), LV_OBJ_FLAG_HIDDEN); }
};

std::string value_in(lv_obj_t *row) { return whole_text(lv_obj_get_child(row, -3)); }
uint32_t chosen_in(lv_obj_t *row) { return lv_dropdown_get_selected(ui_row_control(row)); }

}   // namespace

TEST(dropdown_row_of_the_watch_shows_the_choice_and_an_arrow_before_its_hidden_control)
{
    ChoosingApp app;
    lv_obj_t *const row = app.add_dropdown("1\n6\n11", 2);
    EXPECT_EQ(value_in(row), "11");
    for (const int32_t from_the_end : { -3, -2 }) {
        EXPECT_TRUE(lv_color_eq(ink_on(lv_obj_get_child(row, from_the_end)), UI_COLOR_TEXT_SECONDARY));
    }
    EXPECT_STREQ(lv_label_get_text(lv_obj_get_child(row, -2)), LV_SYMBOL_RIGHT);
    EXPECT_TRUE(lv_obj_has_flag(ui_row_control(row), LV_OBJ_FLAG_HIDDEN));
    EXPECT_TRUE(lv_obj_get_group(ui_row_control(row)) == nullptr);
    lv_dropdown_set_selected(ui_row_control(row), 0);
    lv_obj_send_event(ui_row_control(row), LV_EVENT_VALUE_CHANGED, nullptr);
    EXPECT_EQ(value_in(row), "1");
}

TEST(choice_that_is_too_long_is_whole_below_the_title_and_beside_the_arrow)
{
    ChoosingApp app;
    lv_obj_t *const row = app.add_dropdown("Default (the network that was used last)", 0);
    lv_obj_t *const value = lv_obj_get_child(row, -3), *const arrow = lv_obj_get_child(row, -2);
    EXPECT_TRUE(CardOnPage::place_of(value).x2 < CardOnPage::place_of(arrow).x1);
    EXPECT_FALSE(ends_in_dots(value));
    EXPECT_TRUE(CardOnPage::place_of(value).y1 > CardOnPage::place_of(lv_obj_get_child(row, 1)).y2);
    EXPECT_TRUE(CardOnPage::place_of(arrow).x2 <= CardOnPage::place_of(row).x2);
}

TEST(choice_comes_back_beside_the_title_once_it_is_short)
{
    ChoosingApp app;
    lv_obj_t *const row = app.add_dropdown("Default (the network that was used last)\n6", 0);
    lv_obj_t *const title = lv_obj_get_child(row, 1), *const value = lv_obj_get_child(row, -3);
    lv_dropdown_set_selected(ui_row_control(row), 1);
    lv_obj_send_event(ui_row_control(row), LV_EVENT_VALUE_CHANGED, nullptr);
    app.screen.run(100);
    EXPECT_TRUE(CardOnPage::place_of(value).x1 > CardOnPage::place_of(title).x2);
    EXPECT_TRUE(CardOnPage::place_of(value).y1 < CardOnPage::place_of(title).y2);
}

TEST(tapped_choice_is_told_once_and_its_page_goes)
{
    ChoosingApp app;
    lv_obj_t *const row = app.add_dropdown("1\n6\n11", 1);
    app.open(row);
    EXPECT_EQ(app.pages_over(), 1u);
    EXPECT_TRUE(find_text(app.page_on_top(), "Channel") != nullptr);
    EXPECT_TRUE(app.is_marked("6") && !app.is_marked("1") && !app.is_marked("11"));
    const Felt felt;
    app.tap(app.choice("11"));
    EXPECT_EQ(Felt::taps(), 1);
    EXPECT_TRUE(app.is_marked("11") && !app.is_marked("6"));
    EXPECT_TRUE(chosen_in(row) == 2 && value_in(row) == "11" && s_told == 1);
    app.screen.run(200 + SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
}

TEST(choice_in_use_may_be_tapped_and_nothing_is_told)
{
    ChoosingApp app;
    lv_obj_t *const row = app.add_dropdown("1\n6", 1);
    app.open(row);
    app.tap(app.choice("6"));
    app.screen.run(200 + SLIDE_MS);
    EXPECT_TRUE(app.pages_over() == 0 && s_told == 0 && chosen_in(row) == 1);
}

TEST(choices_open_with_the_one_in_use_in_sight)
{
    ChoosingApp app;
    std::string options = "Option 0";
    for (int i = 1; i < 30; i++) options += "\nOption " + std::to_string(i);
    app.open(app.add_dropdown(options.c_str(), 25));
    const lv_area_t place = CardOnPage::place_of(app.choice("Option 25"));
    EXPECT_TRUE(place.y1 >= 0 && place.y2 < lv_display_get_vertical_resolution(nullptr));
}

TEST(title_among_the_choices_counts_but_cannot_be_chosen)
{
    ChoosingApp app;
    lv_obj_t *const row = app.add_dropdown("\x1F" "Europe\nWarsaw\n\x1F" "Asia\nTokyo", 1);
    app.open(row);
    lv_obj_t *const title = find_text(app.page_on_top(), "Asia");
    EXPECT_TRUE(font_of(title) == ui_caption_font() && lv_color_eq(ink_on(title), UI_COLOR_TEXT_SECONDARY));
    app.tap(title);
    EXPECT_EQ(chosen_in(row), 1u);
    app.tap(app.choice("Tokyo"));
    EXPECT_EQ(chosen_in(row), 3u);
}

TEST(dropdown_that_is_disabled_opens_no_page)
{
    ChoosingApp app;
    lv_obj_t *const row = app.add_dropdown("1\n6", 0);
    lv_obj_add_state(ui_row_control(row), LV_STATE_DISABLED);
    app.open(row);
    EXPECT_EQ(app.pages_over(), 0u);
}

TEST(text_row_of_the_watch_shows_the_text_and_opens_the_page_for_typing)
{
    CardOnPage on;
    lv_obj_t *const field = lv_textarea_create(on.card);
    lv_obj_t *const row = ui_create_card_item(on.card, nullptr, "Name", field);
    EXPECT_TRUE(ui_row_control(row) == field && lv_obj_has_flag(field, LV_OBJ_FLAG_HIDDEN));
    EXPECT_EQ(value_in(row), "Add");
    lv_textarea_set_placeholder_text(field, "none");
    lv_textarea_set_text(field, "");
    EXPECT_EQ(value_in(row), "none");
    lv_textarea_set_text(field, "Lamp");
    EXPECT_EQ(value_in(row), "Lamp");
    on.tap(row);
    EXPECT_TRUE(last_field_page().row == row && last_field_page().field == field);
    EXPECT_EQ(last_field_page().title, "Name");
}

TEST(text_in_a_row_is_its_first_24_characters)
{
    CardOnPage on;
    lv_obj_t *const field = lv_textarea_create(on.card);
    lv_obj_t *const row = ui_create_card_item(on.card, nullptr, "Name", field);
    lv_textarea_set_text(field, "abcdefghijklmnopqrstuvwx");
    EXPECT_EQ(value_in(row), "abcdefghijklmnopqrstuvwx");
    lv_textarea_set_text(field, "abcdefghijklmnopqrstuvwxy");
    EXPECT_EQ(value_in(row), "abcdefghijklmnopqrstuvwx");
}

TEST(password_in_a_row_is_dots_and_says_no_more_than_12)
{
    CardOnPage on;
    lv_obj_t *const field = lv_textarea_create(on.card);
    lv_textarea_set_password_mode(field, true);
    lv_obj_t *const row = ui_create_card_item(on.card, nullptr, "Password", field);
    const auto dots = [](size_t count) {
        std::string text;
        for (size_t i = 0; i < count; i++) text += LV_SYMBOL_BULLET;
        return text;
    };
    lv_textarea_set_text(field, "abc");
    EXPECT_EQ(value_in(row), dots(3));
    lv_textarea_set_text(field, "a password of 27 characters");
    EXPECT_EQ(value_in(row), dots(12));
}

TEST(dropdown_and_field_of_a_small_screen_are_worked_in_their_row)
{
    CardOnPage on(Board::S3);
    lv_obj_t *const field = lv_textarea_create(on.card);
    EXPECT_FALSE(lv_obj_has_flag(ui_row_control(ui_create_card_item(on.card, nullptr, "Name", field)), LV_OBJ_FLAG_HIDDEN));
    lv_obj_t *const row = ui_create_card_dropdown(on.card, nullptr, "Channel", "1\n6", 0, nullptr);
    EXPECT_FALSE(lv_obj_has_flag(ui_row_control(row), LV_OBJ_FLAG_HIDDEN));
    on.tap(ui_row_control(row));
    EXPECT_TRUE(lv_dropdown_is_open(ui_row_control(row)));
}
#endif /* LVGL_HOST_TEST */
