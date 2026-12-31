#if defined(LVGL_HOST_TEST)
/**
 * @file  channel_pages_test.cpp
 * @brief The way from the first page to a message and back, what counts as new, and what happens when somebody writes meanwhile.
 */
#include "open_mesh.h"

#include "tools/host_test.h"
#include "ui_kit/page_slide.h"
#include "ui_kit/tests/lvgl/board_of_test.h"

#include <functional>

using namespace mesh;

static const char NOTHING_NEW[] = "  " LV_SYMBOL_RIGHT, ONE_NEW[] = "1 new  " LV_SYMBOL_RIGHT, TWO_NEW[] = "2 new  " LV_SYMBOL_RIGHT;

static lv_obj_t *page_of(lv_obj_t *content) { return static_cast<lv_obj_t *>(lv_obj_get_user_data(content)); }

static lv_area_t place_of(lv_obj_t *widget)
{
    lv_obj_update_layout(widget);
    lv_area_t place;
    lv_obj_get_coords(widget, &place);
    return place;
}

/* What moves under the finger when a list is longer than the display. */
static lv_obj_t *scrolled_by(lv_obj_t *widget)
{
    lv_obj_update_layout(widget);
    while (lv_obj_get_scroll_bottom(widget) <= 0) widget = lv_obj_get_parent(widget);
    return widget;
}

TEST(mesh_pages_lead_to_a_message_and_back_one_by_one)
{
    OpenMesh app;
    app.hear_text("Hello there");
    EXPECT_FALSE(app.shows("Hello there"));
    app.click_row("Channels");
    EXPECT_TRUE(app.shows("c3d4: Hello there"));
    app.click_found("Public channel");
    EXPECT_TRUE(app.shows("Hello there"));
    EXPECT_TRUE(app.shows("c3d4 \xC2\xB7 00:00"));           /* the time of FakeMesh */
    app.click_found("Hello there");
    EXPECT_EQ(app.value("From"), "Node c3d4");
    EXPECT_EQ(app.value("State"), "Received");
    app.go_back();
    EXPECT_TRUE(app.shows("Hello there") && !app.shows("State"));
    app.go_back();
    EXPECT_TRUE(app.shows("c3d4: Hello there") && !app.shows("Hello there"));
    app.go_back();
    EXPECT_TRUE(app.shows("Silent") && !app.shows("Public channel"));
}

TEST(mesh_channel_nobody_has_written_on_says_so)
{
    OpenMesh app;
    EXPECT_EQ(app.value("Channels"), NOTHING_NEW);
    app.click_row("Channels");
    EXPECT_TRUE(app.shows("Nothing heard yet"));
    app.click_found("Public channel");
    EXPECT_TRUE(app.shows("Nothing heard yet. What others nearby write on this channel is shown here."));
}

TEST(mesh_choices_stay_where_they_are_with_forty_messages)
{
    OpenMesh app;
    app.hear_text("The node is known");
    const lv_area_t silent = place_of(app.text("Silent")), channels = place_of(app.text("Channels"));
    for (size_t i = 0; i < Conversation::MOST; i++) app.hear_text("Message " + std::to_string(i));
    EXPECT_EQ(app.value("Channels"), "40 new  " LV_SYMBOL_RIGHT);
    EXPECT_EQ(place_of(app.text("Silent")).y1, silent.y1);
    EXPECT_EQ(place_of(app.text("Channels")).y1, channels.y1);
}

TEST(mesh_choices_stay_where_they_are_while_the_watch_sends)
{
    OpenMesh app;
    lv_obj_set_width(app.whole_page(), 480);            /* as wide as leaves the usual line two lines and "Waiting..." one */
    const lv_area_t before = place_of(app.text("Channels"));
    bool was_sending = false;
    for (int i = 0; i < 100; i++) {
        app.run(50);
        was_sending |= app.shows("Sending...") || app.shows("Waiting for a free moment...");
        EXPECT_EQ(place_of(app.text("Channels")).y1, before.y1);
    }
    EXPECT_TRUE(was_sending);
    EXPECT_TRUE(app.shows("Listening on LongFast, 869.525 MHz"));
}

TEST(mesh_line_to_write_is_above_the_newest_message)
{
    OpenMesh app;
    app.hear_text("Older");
    app.hear_text("Newer");
    app.open_channel();
    EXPECT_TRUE(place_of(app.text("Write")).y2 < place_of(app.text("Newer")).y1);
    EXPECT_TRUE(place_of(app.text("Newer")).y2 < place_of(app.text("Older")).y1);
}

TEST(mesh_message_is_new_until_the_page_of_its_channel_was_open)
{
    OpenMesh app;
    app.hear_text("One");
    app.hear_text("Two");
    EXPECT_EQ(app.value("Channels"), TWO_NEW);
    app.click_row("Channels");
    EXPECT_TRUE(app.shows("2 new"));
    app.go_back();
    EXPECT_EQ(app.value("Channels"), TWO_NEW);          /* the list alone does not show them */
    app.open_channel();
    app.go_back();
    app.run(100);
    EXPECT_FALSE(app.shows("2 new"));
    app.go_back();
    app.run(100);
    EXPECT_EQ(app.value("Channels"), NOTHING_NEW);
}

TEST(mesh_messages_are_as_new_after_a_restart_as_before)
{
    OpenMesh app;
    app.hear_text("Seen");
    app.open_channel();
    app.go_back();
    app.go_back();
    app.hear_text("Not seen");
    app.close();
    app.open_again();
    EXPECT_EQ(app.value("Channels"), ONE_NEW);
    app.open_channel();
    app.close();
    app.open_again();
    EXPECT_EQ(app.value("Channels"), NOTHING_NEW);
}

TEST(mesh_messages_of_an_older_version_are_on_the_public_channel_and_not_new)
{
    OpenMesh app;
    app.close();
    app.mesh.history_file.text = "message\ta1b2c3d4\t00000001\t0\t0\tFrom before\n";
    app.open_again();
    EXPECT_EQ(app.value("Channels"), NOTHING_NEW);
    app.open_channel();
    EXPECT_TRUE(app.shows("From before"));
}

TEST(mesh_message_changes_only_the_numbers_on_the_first_page_and_the_list)
{
    OpenMesh app;
    app.hear_text("One");
    EXPECT_EQ(app.value("Channels"), ONE_NEW);
    app.click_row("Channels");
    const lv_area_t before = place_of(app.text("Public channel"));
    app.hear_text("Two");
    EXPECT_TRUE(app.shows("2 new") && app.shows("c3d4: Two"));
    EXPECT_EQ(place_of(app.text("Public channel")).y1, before.y1);
}

TEST(mesh_message_on_the_open_channel_appears_at_once_and_is_not_new)
{
    OpenMesh app;
    app.open_channel();
    app.hear_text("Hello");
    EXPECT_TRUE(app.shows("Hello"));
    app.go_back();
    app.run(100);
    EXPECT_TRUE(app.shows("c3d4: Hello") && !app.shows("1 new"));
    app.go_back();
    app.run(100);
    EXPECT_EQ(app.value("Channels"), NOTHING_NEW);
}

TEST(mesh_message_that_comes_over_the_page_of_another_is_shown_when_that_has_gone)
{
    OpenMesh app;
    app.hear_text("One");
    app.open_channel();
    app.click_found("One");
    app.hear_text("Two");
    EXPECT_FALSE(app.shows("Two"));
    app.go_back();
    EXPECT_TRUE(app.shows("Two"));
}

TEST(mesh_message_that_nobody_saw_over_the_page_of_another_stays_new)
{
    OpenMesh app;
    app.hear_text("One");
    app.open_channel();
    app.click_found("One");
    app.hear_text("Two");
    app.close();
    app.open_again();
    EXPECT_EQ(app.value("Channels"), ONE_NEW);
}

TEST(mesh_message_that_comes_on_the_pages_of_nodes_and_names_is_counted_afterwards)
{
    OpenMesh app;
    for (const char *const page : { "Nodes", "My name" }) {
        app.click_row(page);
        app.hear_text("Hello");
        app.go_back();
        app.run(100);
    }
    EXPECT_EQ(app.value("Channels"), TWO_NEW);
}

TEST(mesh_message_on_the_open_channel_is_new_while_the_display_is_dark)
{
    OpenMesh app;
    app.open_channel();
    app.power->screen_off();
    app.hear_text("In the dark");
    EXPECT_FALSE(app.shows("In the dark"));
    app.close();
    app.open_again();
    EXPECT_EQ(app.value("Channels"), ONE_NEW);
    app.open_channel();
    app.power->screen_off();
    app.hear_text("Again");
    app.power->screen_on();
    EXPECT_TRUE(app.shows("Again"));
    app.close();
    app.open_again();
    EXPECT_EQ(app.value("Channels"), NOTHING_NEW);
}

/* In the first case the page for typing of the watch, in the second a message or an alarm that lights the display by itself. */
TEST(mesh_message_that_comes_while_something_covers_the_channel_stays_new)
{
    OpenMesh app;
    const std::function<lv_obj_t *()> covers[] = {
        [&] { return page_of(ui_slide_page_in(app.text("Write"), "Write", [](lv_event_t *) {})); },
        [] {
            lv_obj_t *const cover = lv_obj_create(lv_layer_top());
            lv_obj_set_size(cover, LV_PCT(100), LV_PCT(100));
            return cover;
        },
    };
    for (const auto &cover_with : covers) {
        app.open_channel();
        lv_obj_t *cover = cover_with();
        app.run(500);
        app.power->screen_off();
        app.hear_text("Not seen");
        app.power->screen_on();
        app.run(500);
        lv_obj_delete(cover);
        app.close();
        app.open_again();
        EXPECT_EQ(app.value("Channels"), ONE_NEW);
        app.open_channel();
        cover = cover_with();
        app.run(500);
        lv_obj_delete(cover);
        app.run(500);                       /* now it is in sight, without another message */
        app.close();
        app.open_again();
        EXPECT_EQ(app.value("Channels"), NOTHING_NEW);
    }
}

/* The row whose label this is. */
static lv_obj_t *row_of(lv_obj_t *label) { return lv_obj_get_parent(lv_obj_get_parent(label)); }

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

TEST(mesh_channel_sends_what_was_typed)
{
    OpenMesh app;
    app.run(5000);
    app.open_channel();
    app.type("Write", "Hello");
    EXPECT_STREQ(lv_textarea_get_text(app.field("Write")), "");
    app.run(3000);
    EXPECT_TRUE(app.shows("Hello"));
    EXPECT_TRUE(app.shows("Sent"));
    EXPECT_EQ(app.mesh.radio.sent.size(), 2u);
    app.type("Write", "   ");
    EXPECT_EQ(app.mesh.radio.sent.size(), 2u);
    app.go_back();
    app.run(100);
    EXPECT_TRUE(app.shows("You: Hello"));
    app.go_back();
    app.run(100);
    EXPECT_EQ(app.value("Channels"), NOTHING_NEW);
}

TEST(mesh_channel_keeps_a_text_that_is_too_long)
{
    OpenMesh app;
    std::string text;
    for (int i = 0; i < 150; i++) text += "\xC5\xBC";
    app.open_channel();
    app.type("Write", text.c_str());
    EXPECT_EQ(text, lv_textarea_get_text(app.field("Write")));
    EXPECT_TRUE(find_text(lv_layer_top(), "Too long to send") != nullptr);
}

TEST(mesh_channel_shows_the_latest_of_many_messages)
{
    OpenMesh app;
    for (int i = 0; i < 25; i++) app.hear_text("Message " + std::to_string(i));
    app.open_channel();
    EXPECT_TRUE(app.shows("Message 24"));
    EXPECT_TRUE(app.shows("Message 5"));
    EXPECT_FALSE(app.shows("Message 4"));
    EXPECT_TRUE(app.shows("The latest 20 of 25."));
}

TEST(mesh_channel_does_not_draw_the_list_under_a_finger)
{
    OpenMesh app;
    app.run(5000);
    app.open_channel();
    ScriptedInput &finger = ScriptedScreen::get().finger;
    ScriptedScreen::get().press(finger, 5, 5);
    app.run(100);
    app.hear_text("Hello");
    EXPECT_FALSE(app.shows("Hello"));
    ScriptedScreen::get().lift(finger);
    app.run(200);
    EXPECT_TRUE(app.shows("Hello"));
}

TEST(mesh_channel_without_memory_keeps_its_rows_and_what_it_could_not_show_stays_new)
{
    OpenMesh app;
    app.open_channel();
    app.hear_text("Hello");
    {
        LvglShortage shortage;
        shortage.allow(12 * 1024);
        app.hear_text("Again");
        EXPECT_TRUE(app.shows("Hello"));
        EXPECT_FALSE(app.shows("Again"));
    }
    app.close();
    app.open_again();
    EXPECT_EQ(app.value("Channels"), ONE_NEW);
    app.open_channel();
    EXPECT_TRUE(app.shows("Again"));
}
#endif
