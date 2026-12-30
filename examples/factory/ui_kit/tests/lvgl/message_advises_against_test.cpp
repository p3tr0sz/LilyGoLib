#if defined(LVGL_HOST_TEST)
/**
 * @file  message_advises_against_test.cpp
 * @brief MessageStyle::AdvisesAgainst: "Cancel" is what a person presses without thinking, and what was meant for the page
 *        before presses nothing.
 */
#include "back_button.h"
#include "board_of_test.h"
#include "message_over_app.h"
#include "tools/host_test.h"
#include "ui_kit/theme.h"

namespace {

constexpr uint32_t READ_MS = 600;           /* longer than a press counts for nothing */

struct Warned : AppBelow {
    bool ask() { return box.open("Restart now?", "A recording will be cut off.", { "Anyway", "Cancel" }, MessageStyle::AdvisesAgainst); }

    std::string heard;
    MessageBox box{ [this](size_t button) { heard += " " + std::to_string(button); } };
};

lv_point_t middle(lv_obj_t *widget)
{
    lv_obj_update_layout(widget);
    lv_area_t area;
    lv_obj_get_coords(widget, &area);
    return { (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2 };
}

bool has_text_in(lv_obj_t *button, lv_color_t color)
{
    return lv_color_eq(lv_obj_get_style_text_color(find_widget(button, &lv_label_class), LV_PART_MAIN), color);
}

}   // namespace

TEST(message_against_has_the_way_out_as_its_large_button_on_the_watch)
{
    Warned watch;
    watch.ask();
    watch.screen.run(50);
    lv_obj_t *const cancel = button_with("Cancel"), *const anyway = button_with("Anyway");
    EXPECT_TRUE(middle(cancel).y < middle(anyway).y);
    EXPECT_EQ(lv_obj_get_height(cancel), 82);
    EXPECT_EQ(lv_obj_get_height(anyway), 64);
    EXPECT_TRUE(lv_color_eq(lv_obj_get_style_bg_color(cancel, LV_PART_MAIN), UI_COLOR_ACCENT));
    EXPECT_EQ(lv_obj_get_style_bg_opa(cancel, LV_PART_MAIN), LV_OPA_COVER);
    EXPECT_EQ(lv_obj_get_style_bg_opa(anyway, LV_PART_MAIN), LV_OPA_TRANSP);
    EXPECT_TRUE(has_text_in(anyway, UI_COLOR_DANGER));
}

TEST(message_against_looks_as_any_other_on_a_small_screen)
{
    Warned watch;
    const OnBoard s3(Board::S3);
    watch.ask();
    watch.screen.run(50);
    EXPECT_EQ(middle(button_with("Cancel")).y, middle(button_with("Anyway")).y);
    EXPECT_FALSE(has_text_in(button_with("Anyway"), UI_COLOR_DANGER));
}

TEST(message_against_gives_the_encoder_the_way_out_first)
{
    for (const Board board : { Board::Ultra, Board::S3, Board::Pager }) {
        Warned watch;
        const OnBoard on(board);
        watch.ask();
        EXPECT_EQ(word_on(focused_by_keys()), "Cancel");
        watch.screen.run(READ_MS);
        watch.press_enter();
        EXPECT_EQ(watch.heard, " 1");
    }
}

TEST(message_against_does_not_hear_a_second_tap_meant_for_the_page_before)
{
    for (const Board board : ALL_BOARDS) {
        for (const char *word : { "Anyway", "Cancel" }) {
            Warned watch;
            const OnBoard on(board);
            watch.ask();
            watch.screen.run(200);
            watch.tap(button_with(word));
            watch.screen.run(READ_MS);
            EXPECT_EQ(watch.heard, "");
            EXPECT_TRUE(watch.box.is_open());
            if (!watch.box.is_open()) continue;
            watch.tap(button_with(word));
            EXPECT_EQ(watch.heard, word == std::string("Anyway") ? " 0" : " 1");
        }
    }
}

TEST(message_against_does_not_hear_a_press_that_began_too_soon_however_long_it_is)
{
    for (const Board board : ALL_BOARDS) {
        Warned watch;
        const OnBoard on(board);
        watch.screen.keyboard.key = LV_KEY_ENTER;
        for (ScriptedInput *const input : { &watch.screen.finger, &watch.screen.encoder, &watch.screen.keyboard }) {
            watch.ask();
            watch.screen.run(200);
            const lv_point_t place = middle(button_with("Anyway"));
            watch.screen.press(*input, place.x, place.y);
            watch.screen.run(2000);
            watch.screen.lift(*input);
            watch.screen.run(50);
            EXPECT_EQ(watch.heard, "");
            EXPECT_TRUE(watch.box.is_open());
        }
    }
}

/* From the hold that it asks about: the widget under it stays, as in an app, or goes, as in the power menu. */
TEST(message_against_does_not_hear_a_finger_that_is_down_since_before)
{
    for (const char *word : { "Anyway", "Cancel" }) {
        for (const bool goes : { false, true }) {
            Warned watch;
            watch.ask();
            watch.screen.run(50);
            const lv_point_t place = middle(button_with(word));
            watch.box.close();
            lv_obj_t *const held = lv_button_create(lv_screen_active());
            lv_obj_set_size(held, LV_PCT(100), LV_PCT(100));
            watch.screen.run(50);
            watch.screen.press(watch.screen.finger, place.x, place.y);
            if (goes) lv_obj_delete(held);
            watch.ask();
            watch.screen.run(2000);
            watch.screen.lift(watch.screen.finger);
            watch.screen.run(50);
            EXPECT_EQ(watch.heard, "");
            EXPECT_TRUE(watch.box.is_open());
            if (!goes) lv_obj_delete(held);
        }
    }
}

TEST(message_against_goes_back_at_once)
{
    Warned watch;
    watch.ask();
    watch.screen.run(50);
    const lv_point_t place = middle(button_with("Cancel"));         /* a swipe that begins on the button itself */
    watch.screen.press(watch.screen.finger, 100, place.y);
    watch.screen.slide(watch.screen.finger, 250, 0, 200);
    watch.screen.lift(watch.screen.finger);
    watch.screen.run(500);
    EXPECT_EQ(watch.heard, " 1");
}

#endif /* LVGL_HOST_TEST */
