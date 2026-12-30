#if defined(LVGL_HOST_TEST)
/**
 * @file  mesh_screen_test.cpp
 * @brief What the app shows of the mesh, what a person does with it, and that it closes in every state.
 */
#include "open_mesh.h"

#include "tools/host_test.h"

using namespace mesh;

TEST(mesh_screen_starts_to_listen)
{
    OpenMesh app;
    EXPECT_TRUE(app.mesh.radio.is_on);
    app.run(5000);
    EXPECT_TRUE(app.shows("Listening on LongFast, 869.525 MHz"));
    EXPECT_TRUE(app.shows("Nothing heard yet. Whoever is on the public channel nearby is shown here."));
    app.close();
    EXPECT_FALSE(app.mesh.radio.is_on);
}

TEST(mesh_screen_says_that_the_radio_did_not_start)
{
    OpenMesh app(false);
    EXPECT_TRUE(app.shows("The LoRa radio did not start. Restart the watch and try again."));
    app.type("Write", "Hello");
    EXPECT_STREQ(lv_textarea_get_text(app.field("Write")), "Hello");
    EXPECT_TRUE(find_text(lv_layer_top(), "The radio is off") != nullptr);
}

TEST(mesh_screen_shows_a_message_and_its_page)
{
    OpenMesh app;
    app.hear_text("Hello there");
    EXPECT_TRUE(app.shows("Hello there"));
    EXPECT_TRUE(app.shows("c3d4 \xC2\xB7 00:00"));           /* the time of FakeMesh */
    app.click_found("Hello there");
    EXPECT_EQ(app.value("From"), "Node c3d4");
    EXPECT_EQ(app.value("State"), "Received");
    app.go_back();
    EXPECT_FALSE(app.shows("State"));
}

TEST(mesh_screen_sends_what_was_typed)
{
    OpenMesh app;
    app.run(5000);
    app.type("Write", "Hello");
    EXPECT_STREQ(lv_textarea_get_text(app.field("Write")), "");
    app.run(3000);
    EXPECT_TRUE(app.shows("Hello"));
    EXPECT_TRUE(app.shows("Sent"));
    EXPECT_EQ(app.mesh.radio.sent.size(), 2u);
    app.type("Write", "   ");
    EXPECT_EQ(app.mesh.radio.sent.size(), 2u);
}

TEST(mesh_screen_keeps_a_text_that_is_too_long)
{
    OpenMesh app;
    std::string text;
    for (int i = 0; i < 150; i++) text += "\xC5\xBC";
    app.type("Write", text.c_str());
    EXPECT_EQ(text, lv_textarea_get_text(app.field("Write")));
    EXPECT_TRUE(find_text(lv_layer_top(), "Too long to send") != nullptr);
}

TEST(mesh_screen_lists_the_nodes_and_keeps_the_list_up_to_date)
{
    OpenMesh app;
    app.hear_text("Hello");
    EXPECT_EQ(app.value("Nodes"), "1  " LV_SYMBOL_RIGHT);
    app.click_row("Nodes");
    EXPECT_TRUE(app.shows("Node c3d4"));
    EXPECT_TRUE(app.shows("-90 dBm"));
    app.hear_text("Hi", 0x1234);
    EXPECT_TRUE(app.shows("Node 1234"));
    EXPECT_FALSE(app.shows("Hi"));              /* that list lies below */
    app.click_found("Node c3d4");
    EXPECT_EQ(app.value("Number"), "!a1b2c3d4");
    EXPECT_EQ(app.value("Way"), "1 hop");
    app.go_back();
    app.go_back();
    EXPECT_TRUE(app.shows("Hi"));
    EXPECT_EQ(app.value("Nodes"), "2  " LV_SYMBOL_RIGHT);
}

TEST(mesh_screen_shows_the_latest_of_many_messages)
{
    OpenMesh app;
    for (int i = 0; i < 25; i++) app.hear_text("Message " + std::to_string(i));
    EXPECT_TRUE(app.shows("Message 24"));
    EXPECT_TRUE(app.shows("Message 5"));
    EXPECT_FALSE(app.shows("Message 4"));
    EXPECT_TRUE(app.shows("The latest 20 of 25."));
}

TEST(mesh_screen_gives_the_watch_new_names)
{
    OpenMesh app;
    app.click_row("My name");
    app.type("Name", "Anna's watch");
    app.type("Short", "ANNA");
    EXPECT_EQ(app.mesh.settings_file.text, "{\"silent\":false,\"keep_listening\":false,\"long_name\":\"Anna's watch\",\"short_name\":\"ANNA\"}\n");
    app.mesh.settings_file.can_write = false;
    app.type("Short", "AW");
    EXPECT_TRUE(find_text(lv_layer_top(), "The name was not saved") != nullptr);
    app.go_back();
    EXPECT_EQ(app.value("My name"), "AW  " LV_SYMBOL_RIGHT);
}

static void flip(OpenMesh &app, const char *title)
{
    lv_obj_t *const flipped = app.field(title);
    lv_obj_set_state(flipped, LV_STATE_CHECKED, !lv_obj_has_state(flipped, LV_STATE_CHECKED));
    lv_obj_send_event(flipped, LV_EVENT_VALUE_CHANGED, nullptr);
    app.run(100);
}

TEST(mesh_screen_switches_the_silence_on)
{
    OpenMesh app;
    flip(app, "Silent");
    app.run(5000);
    EXPECT_TRUE(app.shows("Silent on LongFast, 869.525 MHz"));
    EXPECT_TRUE(app.mesh.radio.sent.empty());
    app.close();
    app.open_again();
    EXPECT_TRUE(lv_obj_has_state(app.field("Silent"), LV_STATE_CHECKED));
    app.mesh.settings_file.can_write = false;
    flip(app, "Silent");
    EXPECT_TRUE(find_text(lv_layer_top(), "This was not saved") != nullptr);
}

TEST(mesh_screen_keeps_listening_when_a_person_wants_it)
{
    OpenMesh app;
    flip(app, "Keep listening");
    app.close();
    EXPECT_TRUE(app.mesh.settings_file.text.find("\"keep_listening\":true") != std::string::npos);
    app.open_again();
    EXPECT_TRUE(lv_obj_has_state(app.field("Keep listening"), LV_STATE_CHECKED));
    app.mesh.settings_file.can_write = false;
    flip(app, "Keep listening");
    EXPECT_TRUE(find_text(lv_layer_top(), "This was not saved") != nullptr);
}

TEST(mesh_screen_gives_notice_only_in_the_dark_and_only_when_it_is_wanted)
{
    OpenMesh app;
    app.power->screen_off();
    app.hear_text("Nobody wants to know");
    EXPECT_TRUE(app.mesh.notice.texts.empty());
    app.power->screen_on();
    flip(app, "Keep listening");
    app.hear_text("Seen");
    EXPECT_TRUE(app.mesh.notice.texts.empty());
    app.power->screen_off();
    app.hear_text("In the dark");
    EXPECT_TRUE(app.mesh.notice.texts == std::vector<std::string>{ "In the dark" });
    app.power->screen_on();
    EXPECT_TRUE(app.mesh.notice.texts.empty());
}

TEST(mesh_screen_ignores_a_node_and_listens_to_it_again)
{
    OpenMesh app;
    app.hear_text("Hello");
    app.click_row("Nodes");
    app.click_found("Node c3d4");
    flip(app, "Ignore");
    app.go_back();
    EXPECT_TRUE(app.shows("Ignored"));
    app.go_back();
    EXPECT_FALSE(app.shows("Hello"));
    app.hear_text("Again");
    EXPECT_FALSE(app.shows("Again"));
    app.click_row("Nodes");
    app.click_found("Node c3d4");
    EXPECT_TRUE(lv_obj_has_state(app.field("Ignore"), LV_STATE_CHECKED));
    flip(app, "Ignore");
    app.go_back();
    app.go_back();
    EXPECT_TRUE(app.shows("Hello"));
}

TEST(mesh_screen_always_lists_the_ignored_nodes)
{
    OpenMesh app;
    app.hear_text("Hello");
    app.click_row("Nodes");
    app.click_found("Node c3d4");
    flip(app, "Ignore");
    app.go_back();
    for (NodeNumber number = 0x1000; number < 0x1000 + 25; number++) app.hear_text("Hi", number);
    EXPECT_TRUE(app.shows("The latest 20 of 25."));
    app.click_found("Node c3d4");
    flip(app, "Ignore");
    app.go_back();
    EXPECT_FALSE(app.shows("Node c3d4"));       /* one of 26 others, heard before all of them */
}

TEST(mesh_screen_says_that_the_history_is_lost)
{
    OpenMesh app;
    app.close();
    app.mesh.history_file.is_damaged = true;
    app.open_again();
    EXPECT_TRUE(find_text(lv_layer_top(), "Older messages and nodes could not be read") != nullptr);
    app.close();
    lv_obj_clean(lv_layer_top());
    app.open_again();
    EXPECT_TRUE(find_text(lv_layer_top(), "Older messages and nodes could not be read") == nullptr);
}

TEST(mesh_screen_asks_who_is_here)
{
    OpenMesh app;
    app.run(5000);
    app.click_row("Nodes");
    app.click_row("Who is here?");
    EXPECT_TRUE(find_text(lv_layer_top(), "Asking everybody nearby") != nullptr);
    app.run(3000);
    EXPECT_EQ(app.mesh.radio.sent.size(), 2u);
    app.click_row("Who is here?");
    EXPECT_TRUE(find_text(lv_layer_top(), "Not more than once a minute") != nullptr);
}

TEST(mesh_screen_draws_nothing_in_the_dark)
{
    OpenMesh app;
    app.run(5000);
    app.power->screen_off();
    app.hear_text("Hello");
    app.run(1000);
    EXPECT_FALSE(app.shows("Hello"));
    app.power->screen_on();
    EXPECT_TRUE(app.shows("Hello"));
}

TEST(mesh_screen_does_not_draw_the_list_under_a_finger)
{
    OpenMesh app;
    app.run(5000);
    ScriptedInput &finger = ScriptedScreen::get().finger;
    ScriptedScreen::get().press(finger, 5, 5);
    app.run(100);
    app.hear_text("Hello");
    EXPECT_FALSE(app.shows("Hello"));
    ScriptedScreen::get().lift(finger);
    app.run(200);
    EXPECT_TRUE(app.shows("Hello"));
}

TEST(mesh_screen_keeps_its_rows_without_memory_for_new_ones)
{
    OpenMesh app;
    app.hear_text("Hello");
    {
        LvglShortage shortage;
        shortage.allow(12 * 1024);
        app.hear_text("Again");
        EXPECT_TRUE(app.shows("Hello"));
        EXPECT_FALSE(app.shows("Again"));
    }
    app.hear_text("Third");
    EXPECT_TRUE(app.shows("Again"));
}

TEST(mesh_screen_closes_from_every_state)
{
    ScriptedScreen::get().run(5000);            /* until the message of the test before has gone */
    EXPECT_TRUE(closes_properly<OpenMesh>([](OpenMesh &) {}));
    EXPECT_TRUE(closes_properly<OpenMesh>([](OpenMesh &app) {
        app.hear_text("Hello");
        app.type("Write", "Hi");
    }));
    EXPECT_TRUE(closes_properly<OpenMesh>([](OpenMesh &app) {
        app.hear_text("Hello");
        app.click_found("Hello");
    }));
    EXPECT_TRUE(closes_properly<OpenMesh>([](OpenMesh &app) {
        app.hear_text("Hello");
        app.click_row("Nodes");
        app.click_found("Node c3d4");
    }));
    EXPECT_TRUE(closes_properly<OpenMesh>([](OpenMesh &app) {
        app.click_row("My name");
        app.type("Name", "Anna");
        app.power->screen_off();
    }));
}
#endif
