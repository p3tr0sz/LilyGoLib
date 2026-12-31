#if defined(LVGL_HOST_TEST)
/**
 * @file  row_list_test.cpp
 * @brief A list of Mesh that is drawn again: the row of an encoder keeps the focus and stays in sight, and the list stays where it was.
 */
#include "open_mesh.h"

#include "tools/host_test.h"
#include "ui_kit/tests/lvgl/board_of_test.h"

using namespace mesh;

static void turn_to(OpenMesh &app, const char *text)
{
    for (uint32_t i = 0; i < lv_group_get_obj_count(app.group()) && lv_group_get_focused(app.group()) != row_of(app.text(text)); i++) {
        ScriptedScreen::get().encoder.turned = 1;
        app.run(50);
    }
}

TEST(mesh_encoder_stays_on_its_row_when_the_list_is_drawn_again)
{
    const OnBoard pager(Board::Pager);
    OpenMesh app;
    app.click_row("Channels");
    app.run(400);
    turn_to(app, "Public channel");
    app.hear_text("One");
    EXPECT_TRUE(lv_group_get_focused(app.group()) == row_of(app.text("Public channel")));
    EXPECT_TRUE(lv_obj_has_state(row_of(app.text("Public channel")), LV_STATE_FOCUS_KEY));
    ScriptedScreen::get().press(ScriptedScreen::get().encoder);
    ScriptedScreen::get().lift(ScriptedScreen::get().encoder);
    app.run(400);
    EXPECT_TRUE(app.shows("Write"));
    turn_to(app, "One");
    app.hear_text("Two");
    EXPECT_TRUE(lv_group_get_focused(app.group()) == row_of(app.text("One")));
}

TEST(mesh_encoder_row_stays_in_sight_when_a_long_list_is_drawn_again)
{
    const OnBoard pager(Board::Pager);
    OpenMesh app;
    for (int i = 0; i < 15; i++) app.hear_text("Message " + std::to_string(i));
    app.open_channel();
    for (const char *const text : { "Message 14", "Message 7", "Message 0" }) {
        turn_to(app, text);
        app.run(500);
        lv_obj_t *const list = scrolled_by(app.text("Write"));
        app.hear_text(std::string("After ") + text);
        app.run(500);
        lv_obj_t *const row = row_of(app.text(text));
        EXPECT_TRUE(lv_group_get_focused(app.group()) == row);
        const lv_area_t place = place_of(row), sight = place_of(list);
        EXPECT_TRUE(place.y1 >= sight.y1 && place.y2 <= sight.y2);
        EXPECT_TRUE(lv_obj_get_scroll_bottom(list) >= 0);
    }
}

/* As on a board with a touch screen and keys. */
TEST(mesh_list_does_not_scroll_back_to_the_row_a_finger_was_on)
{
    const OnBoard with_keys(Board::Pager);
    OpenMesh app;
    for (int i = 0; i < 15; i++) app.hear_text("Message " + std::to_string(i));
    app.open_channel();
    lv_group_focus_obj(row_of(app.text("Message 14")));
    app.run(500);
    lv_obj_t *const list = scrolled_by(app.text("Message 2"));
    lv_obj_scroll_to_y(list, 500, LV_ANIM_OFF);
    app.hear_text("One more");
    app.run(500);
    EXPECT_EQ(lv_obj_get_scroll_y(list), 500);
    EXPECT_TRUE(lv_obj_has_flag(row_of(app.text("Message 14")), LV_OBJ_FLAG_SCROLL_ON_FOCUS));     /* for keys that come to it later */
}

TEST(mesh_channel_is_where_it_was_left_after_the_page_of_a_message)
{
    OpenMesh app;
    for (int i = 0; i < 15; i++) app.hear_text("Message " + std::to_string(i));
    app.open_channel();
    lv_obj_t *const list = scrolled_by(app.text("Message 2"));
    lv_obj_scroll_to_y(list, 300, LV_ANIM_OFF);
    const lv_area_t before = place_of(app.text("Message 7"));
    app.click_found("Message 7");
    app.go_back();
    app.run(100);
    EXPECT_EQ(lv_obj_get_scroll_y(list), 300);
    EXPECT_EQ(place_of(app.text("Message 7")).y1, before.y1);
}

/* On a board with a touch screen and keys: the page goes by a key while a finger rests on it, and comes again before it has slid away. */
TEST(mesh_finger_may_lift_from_a_row_of_a_page_that_slides_away)
{
    OpenMesh app;
    app.hear_text("Hello");
    app.open_channel();
    const lv_area_t place = place_of(row_of(app.text("Hello")));
    ScriptedInput &finger = ScriptedScreen::get().finger;
    ScriptedScreen::get().press(finger, (place.x1 + place.x2) / 2, (place.y1 + place.y2) / 2);
    app.run(50);
    lv_obj_send_event(last_back_button(), LV_EVENT_CLICKED, nullptr);
    lv_obj_send_event(row_of(app.text("Public channel")), LV_EVENT_CLICKED, nullptr);
    ScriptedScreen::get().lift(finger);
    app.run(500);
    EXPECT_TRUE(app.shows("Hello"));
}
#endif
