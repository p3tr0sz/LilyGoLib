#if defined(LVGL_HOST_TEST)
/**
 * @file  message_look_test.cpp
 * @brief A message fills the screen of the watch, and is a card with room around it on a small one.
 */
#include "message_over_app.h"
#include "tools/host_test.h"

namespace {

struct Size {
    int32_t width, height;
};

struct ScreenOfSize {
    const Size before{ lv_display_get_horizontal_resolution(nullptr), lv_display_get_vertical_resolution(nullptr) };

    explicit ScreenOfSize(Size size) { lv_display_set_resolution(nullptr, size.width, size.height); }
    ~ScreenOfSize() { lv_display_set_resolution(nullptr, before.width, before.height); }
};

constexpr Size SMALL_SCREENS[] = { { 240, 240 }, { 480, 222 } };        /* T-Watch S3, T-LoRa Pager */

lv_obj_t *box_shown() { return lv_obj_get_child(lv_obj_get_child(lv_layer_top(), -1), 0); }

}   // namespace

TEST(message_fills_the_screen_of_the_watch)
{
    AppBelow app;
    Question question;
    question.ask();
    app.screen.run(50);
    EXPECT_EQ(lv_obj_get_width(box_shown()), lv_display_get_horizontal_resolution(nullptr));
    EXPECT_EQ(lv_obj_get_height(box_shown()), lv_display_get_vertical_resolution(nullptr));
    EXPECT_TRUE(lv_obj_get_y(button_with("Rename")) > lv_obj_get_y(button_with("Delete")));
    EXPECT_EQ(lv_obj_get_height(button_with("Delete")), 82);
    EXPECT_EQ(lv_obj_get_height(button_with("Cancel")), 64);
}

TEST(message_is_a_card_on_a_small_screen_with_the_buttons_side_by_side)
{
    AppBelow app;
    for (const Size size : SMALL_SCREENS) {
        const ScreenOfSize screen(size);
        Question question;
        question.ask();
        app.screen.run(50);
        EXPECT_TRUE(lv_obj_get_width(box_shown()) < size.width && lv_obj_get_height(box_shown()) < size.height);
        EXPECT_EQ(lv_obj_get_y(button_with("Rename")), lv_obj_get_y(button_with("Delete")));
    }
}

TEST(message_on_a_small_screen_wants_its_button)
{
    AppBelow app;
    const ScreenOfSize screen(SMALL_SCREENS[0]);
    Question question;
    question.tell();
    app.screen.run(50);
    app.tap(find_text(lv_layer_top(), "Connect to Wi-Fi first"));
    app.screen.run(50);
    EXPECT_TRUE(question.box.is_open());
    app.tap(button_with("OK"));
    EXPECT_EQ(question.heard, " 0");
}
#endif /* LVGL_HOST_TEST */
