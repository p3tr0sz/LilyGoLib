#if defined(LVGL_HOST_TEST)
/**
 * @file  control_rows_test.cpp
 * @brief The controls of a card's rows, worked with a finger and with an encoder: what the app hears.
 */
#include "card_on_page.h"
#include "felt.h"
#include "tools/host_test.h"
#include "ui_kit/theme.h"

namespace {

int s_told = 0;
void told_cb(lv_event_t *) { s_told++; }

bool is_on(lv_obj_t *row) { return lv_obj_has_state(ui_row_control(row), LV_STATE_CHECKED); }

}   // namespace

TEST(switch_row_of_the_watch_turns_wherever_it_is_tapped)
{
    CardOnPage on;
    const Felt felt;
    s_told = 0;
    lv_obj_t *const row = ui_create_card_switch(on.card, LV_SYMBOL_BELL, "Vibrate", true, told_cb);
    EXPECT_TRUE(is_on(row));
    on.tap(lv_obj_get_child(row, 1));
    EXPECT_TRUE(!is_on(row) && s_told == 1 && Felt::taps() == 1);
    on.tap(ui_row_control(row));
    EXPECT_TRUE(is_on(row) && s_told == 2 && Felt::taps() == 2);
    lv_obj_add_state(ui_row_control(row), LV_STATE_DISABLED);
    on.tap(row);
    EXPECT_TRUE(is_on(row) && s_told == 2 && Felt::taps() == 2);
}

TEST(switch_row_of_a_small_screen_turns_only_on_its_switch)
{
    CardOnPage on(Board::S3);
    s_told = 0;
    lv_obj_t *const row = ui_create_card_switch(on.card, nullptr, "Vibrate", false, told_cb);
    on.tap(lv_obj_get_child(row, 0));
    EXPECT_TRUE(!is_on(row) && s_told == 0);
    on.tap(ui_row_control(row));
    EXPECT_TRUE(is_on(row) && s_told == 1);
}

TEST(row_of_the_watch_lights_up_under_the_finger)
{
    CardOnPage on;
    lv_obj_t *const row = ui_create_card_switch(on.card, nullptr, "Vibrate", false, nullptr);
    EXPECT_EQ(lv_obj_get_style_bg_opa(row, LV_PART_MAIN), LV_OPA_TRANSP);
    on.press(row);
    EXPECT_EQ(lv_obj_get_style_bg_opa(row, LV_PART_MAIN), LV_OPA_COVER);
    EXPECT_TRUE(lv_color_eq(lv_obj_get_style_bg_color(row, LV_PART_MAIN), UI_COLOR_CARD_FOCUS));
    /* Wider than the row, up to 4 px from the edges of the card. */
    on.screen.run(500);
    const int32_t wider = lv_obj_get_style_transform_width(row, LV_PART_MAIN);
    EXPECT_EQ(on.place_of(row).x1 - wider, on.place_of(on.card).x1 + 4);
    EXPECT_EQ(on.place_of(row).x2 + wider, on.place_of(on.card).x2 - 4);
    on.screen.lift(on.screen.finger);
}

/* One verb on a pill; the title only names a button that lies in a row. */
TEST(button_row_has_a_pill_on_the_watch_and_a_title_with_a_small_button_elsewhere)
{
    CardOnPage watch;
    s_told = 0;
    lv_obj_t *const pill = ui_create_card_button(watch.card, LV_SYMBOL_PLAY, "Play", "Play it", told_cb);
    EXPECT_TRUE(find_text(pill, "Play") == nullptr);
    watch.tap(ui_row_control(pill));
    EXPECT_EQ(s_told, 1);
    EXPECT_STREQ(lv_label_get_text(lv_obj_get_child(ui_row_control(pill), 0)), "Play it");
    const lv_area_t large = watch.place_of(ui_row_control(pill));
    EXPECT_TRUE(lv_area_get_width(&large) > 250 && lv_area_get_height(&large) >= 82);

    CardOnPage board(Board::S3);
    lv_obj_t *const row = ui_create_card_button(board.card, LV_SYMBOL_PLAY, "Play", "Play it", told_cb);
    EXPECT_TRUE(find_text(row, "Play") != nullptr);
    board.tap(ui_row_control(row));
    EXPECT_EQ(s_told, 2);
    EXPECT_TRUE(lv_color_eq(lv_obj_get_style_bg_color(ui_row_control(row), LV_PART_MAIN), UI_COLOR_ACCENT));
}

TEST(slider_of_a_small_screen_has_a_line_of_its_own)
{
    CardOnPage on(Board::S3);
    lv_obj_t *const row = ui_create_card_slider(on.card, nullptr, "Volume", 0, 100, 40, nullptr);
    lv_obj_t *const slider = ui_row_control(row);
    EXPECT_EQ(lv_slider_get_value(slider), 40);
    EXPECT_TRUE(on.place_of(slider).y1 > on.place_of(lv_obj_get_child(row, 0)).y1);
    const int32_t padding = lv_obj_get_style_pad_left(row, LV_PART_MAIN);
    EXPECT_EQ(on.place_of(slider).x1, on.place_of(row).x1 + padding);
    EXPECT_EQ(on.place_of(slider).x2, on.place_of(row).x2 - padding);
}

TEST(page_stands_still_while_a_slider_is_turned)
{
    CardOnPage on(Board::Pager);
    s_told = 0;
    lv_obj_t *const slider = ui_row_control(ui_create_card_slider(on.card, nullptr, "Volume", 0, 100, 40, told_cb));
    lv_obj_t *const other = lv_button_create(on.card);
    EXPECT_TRUE(lv_obj_has_flag(on.page, LV_OBJ_FLAG_SCROLLABLE));
    lv_group_focus_obj(slider);
    lv_group_set_editing(on.screen.group, true);
    on.screen.encoder.turned = 2;
    on.screen.run(50);
    EXPECT_TRUE(s_told > 0 && lv_slider_get_value(slider) > 40);
    EXPECT_FALSE(lv_obj_has_flag(on.page, LV_OBJ_FLAG_SCROLLABLE));
    lv_group_focus_obj(other);
    EXPECT_TRUE(lv_obj_has_flag(on.page, LV_OBJ_FLAG_SCROLLABLE));
    EXPECT_FALSE(lv_group_get_editing(on.screen.group));
}

TEST(finger_on_a_slider_of_the_watch_leaves_the_page_free_to_scroll)
{
    CardOnPage on;
    lv_obj_t *const row = ui_create_card_item(on.card, nullptr, "Volume", lv_slider_create(on.card));
    on.press(ui_row_control(row));
    on.screen.run(100);
    EXPECT_TRUE(lv_obj_has_flag(on.page, LV_OBJ_FLAG_SCROLLABLE));
    on.screen.lift(on.screen.finger);
}

TEST(page_scrolls_again_after_a_slider_or_a_dropdown_that_was_deleted_in_use)
{
    const auto delete_in_use = [](CardOnPage &on, lv_obj_t *row) {
        on.press(ui_row_control(row));
        EXPECT_FALSE(lv_obj_has_flag(on.page, LV_OBJ_FLAG_SCROLLABLE));
        lv_obj_delete(row);
        EXPECT_TRUE(lv_obj_has_flag(on.page, LV_OBJ_FLAG_SCROLLABLE));
        on.screen.lift(on.screen.finger);
    };
    CardOnPage with_slider(Board::S3);
    delete_in_use(with_slider, ui_create_card_slider(with_slider.card, nullptr, "Volume", 0, 100, 40, nullptr));
    CardOnPage with_dropdown(Board::S3);
    delete_in_use(with_dropdown, ui_create_card_dropdown(with_dropdown.card, nullptr, "Unit", "a\nb", 0, nullptr));
}

TEST(page_stands_still_while_the_choices_of_a_dropdown_are_open)
{
    CardOnPage on(Board::S3);
    s_told = 0;
    lv_obj_t *const dropdown = ui_row_control(ui_create_card_dropdown(on.card, nullptr, "Unit", "km\nmiles", 0, told_cb));
    on.tap(dropdown);
    EXPECT_TRUE(lv_dropdown_is_open(dropdown));
    EXPECT_FALSE(lv_obj_has_flag(on.page, LV_OBJ_FLAG_SCROLLABLE));
    on.tap(dropdown);
    EXPECT_FALSE(lv_dropdown_is_open(dropdown));
    EXPECT_TRUE(lv_obj_has_flag(on.page, LV_OBJ_FLAG_SCROLLABLE));
    EXPECT_EQ(s_told, 0);
}

/* A press starts it, and the next one, the focus going on or the field being deleted end it. */
TEST(keys_are_on_while_somebody_types_into_the_field_of_a_row)
{
    CardOnPage on(Board::Pager);
    lv_obj_t *const field = ui_row_control(ui_create_card_item(on.card, nullptr, "Name", lv_textarea_create(on.card)));
    lv_obj_t *const other = lv_button_create(on.card);
    const auto press_encoder = [&on] {
        on.screen.press(on.screen.encoder);
        on.screen.lift(on.screen.encoder);
    };
    lv_group_focus_obj(field);
    EXPECT_FALSE(are_keys_on());
    press_encoder();
    EXPECT_TRUE(are_keys_on() && lv_group_get_editing(on.screen.group));
    lv_group_focus_obj(other);
    EXPECT_FALSE(are_keys_on() || lv_group_get_editing(on.screen.group));
    lv_group_focus_obj(field);
    press_encoder();
    EXPECT_TRUE(are_keys_on());
    lv_group_send_data(on.screen.group, LV_KEY_ESC);
    EXPECT_FALSE(are_keys_on());
    press_encoder();
    EXPECT_TRUE(are_keys_on());
    lv_obj_delete(lv_obj_get_parent(field));
    EXPECT_FALSE(are_keys_on());
}
#endif /* LVGL_HOST_TEST */
