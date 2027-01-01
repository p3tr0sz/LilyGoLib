#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  shared_node_app_test.cpp
 * @brief The one node of the watch and the app: it goes on when that opens and closes, and sends what is left.
 */
#include "watch_with_node.h"

using namespace mesh;

/* The radio goes on, so nothing is missed and the node is the same. */
TEST(mesh_node_goes_on_when_the_app_opens_and_closes)
{
    Watch watch;
    watch.run(A_MOMENT_MS);
    watch.hear(1, "Hello");
    watch.run(1000);
    const int starts = watch.mesh.radio.starts;
    EXPECT_TRUE(watch.open_app());
    EXPECT_TRUE(watch.radio.is_held_by_app() && !watch.hold.is_held());
    const MeshSession *const session = &watch.node.session();
    EXPECT_EQ(session->messages().count(), 1u);
    EXPECT_EQ(session->new_messages(PUBLIC_CHANNEL), 1u);
    watch.hear(2, "Still there?");
    watch.run(1000);
    EXPECT_EQ(session->messages().count(), 2u);
    watch.close_app();
    EXPECT_TRUE(watch.node.is_listening() && watch.hold.is_held() && !watch.radio.is_held_by_app());
    EXPECT_TRUE(watch.open_app());
    EXPECT_TRUE(&watch.node.session() == session);
    EXPECT_EQ(watch.mesh.radio.starts, starts);
}

TEST(mesh_node_ends_with_the_app_unless_a_person_wants_it)
{
    Watch watch("{\"silent\":true}");
    for (const Listening listening : { Listening::WhileOpen, Listening::Always, Listening::WhileOpen }) {
        EXPECT_TRUE(watch.open_app());
        EXPECT_TRUE(watch.node.is_listening());
        watch.node.session().set_listening(listening);
        watch.close_app();
        EXPECT_EQ(watch.node.is_listening(), listening == Listening::Always);
        EXPECT_EQ(watch.mesh.radio.is_on, listening == Listening::Always);
        EXPECT_EQ(watch.node.is_needed_asleep(), listening == Listening::Always);
        EXPECT_FALSE(watch.node.must_stay_awake());
        watch.run(A_MOMENT_MS);
        EXPECT_EQ(watch.node.is_listening(), listening == Listening::Always);
    }
    EXPECT_EQ(watch.heap.held(), 0u);
    EXPECT_FALSE(watch.hold.is_held());
}

TEST(mesh_does_what_was_chosen_in_the_app_after_another_one_had_the_radio)
{
    Watch watch("{\"silent\":true}");
    watch.open_app();
    EXPECT_TRUE(watch.node.session().set_listening(Listening::Always));
    watch.close_app();
    watch.other.take(&watch.error);
    watch.run(1000);
    EXPECT_TRUE(watch.node.is_waiting_for_radio());
    watch.other.give_back();
    watch.run(A_MOMENT_MS);
    EXPECT_TRUE(watch.node.is_listening());
}

TEST(mesh_sends_what_waits_after_the_app_has_closed)
{
    Watch watch("{\"silent\":true}");
    watch.open_app();
    for (const char *text : { "One", "Two" }) watch.node.session().send_text(PUBLIC_CHANNEL, text);
    watch.close_app();
    EXPECT_TRUE(watch.mesh.radio.sent.empty() && watch.mesh.radio.is_on && watch.node.must_stay_awake());
    EXPECT_FALSE(watch.node.is_needed_asleep());
    watch.hear(1, "Nobody wants to be told");
    watch.run(SharedNode::FINISHES_WITHIN_MS / 2);
    EXPECT_EQ(watch.mesh.radio.sent.size(), 2u);
    EXPECT_FALSE(watch.mesh.radio.is_on || watch.hold.is_held() || watch.node.must_stay_awake());
    EXPECT_EQ(watch.shown, "");
    watch.open_app();
    EXPECT_TRUE(watch.node.session().messages().find(node_number(TEST_MAC), opened(watch.mesh.radio.sent[1])->header.id)->delivery
                == Delivery::Sent);
}

TEST(mesh_does_not_try_for_long_to_send_what_waits)
{
    Watch watch("{\"silent\":true}");
    watch.open_app();
    watch.mesh.radio.is_busy = true;
    watch.node.session().send_text(PUBLIC_CHANNEL, "Hello");
    watch.close_app();
    watch.run(SharedNode::FINISHES_WITHIN_MS - 1000);
    EXPECT_TRUE(watch.mesh.radio.is_on);
    watch.run(1000);
    EXPECT_FALSE(watch.mesh.radio.is_on || watch.hold.is_held() || watch.node.must_stay_awake());
    EXPECT_TRUE(watch.mesh.history_file.text.find("Hello") != std::string::npos);
}

TEST(mesh_that_sends_the_rest_gives_way_and_belongs_to_the_app_again_when_that_opens)
{
    Watch watch("{\"silent\":true}");
    watch.open_app();
    watch.mesh.radio.is_busy = true;
    watch.node.session().send_text(PUBLIC_CHANNEL, "Hello");
    watch.close_app();
    watch.run(1000);
    EXPECT_TRUE(watch.open_app());
    watch.run(SharedNode::FINISHES_WITHIN_MS * 2);
    EXPECT_TRUE(watch.mesh.radio.is_on && !watch.node.session().is_at_rest());
    watch.close_app();
    EXPECT_TRUE(watch.other.take(&watch.error));
    EXPECT_FALSE(watch.mesh.radio.is_on);
    watch.other.give_back();
    watch.run(A_MOMENT_MS);
    EXPECT_FALSE(watch.mesh.radio.is_on);
}

TEST(mesh_gives_the_radio_to_nobody_while_the_app_is_open)
{
    Watch watch;
    watch.open_app();
    EXPECT_FALSE(watch.other.take(&watch.error));
    EXPECT_STREQ(watch.error.message, "LoRa radio is in use by an app on the watch.");
    watch.node.give_way();
    watch.run(1000);
    EXPECT_TRUE(watch.node.is_listening() && watch.radio.is_held_by_app());
}

TEST(mesh_app_asks_others_for_the_radio_and_does_not_open_without_it)
{
    Watch watch("");
    watch.other.take(&watch.error);
    PartHold for_ever{ watch.radio, "somebody who stays", nullptr };
    EXPECT_TRUE(for_ever.take(&watch.error) == false);
    EXPECT_FALSE(watch.open_app());                     /* `other` does not let go either */
    EXPECT_STREQ(watch.error.message, "LoRa radio is in use by somebody else.");
    EXPECT_EQ(watch.heap.held(), 0u);
    watch.other.give_back();
    EXPECT_TRUE(watch.open_app());
}

TEST(mesh_app_does_not_open_without_memory)
{
    Watch watch("");
    watch.heap.large_blocks = 1;
    EXPECT_FALSE(watch.open_app());
    EXPECT_TRUE(strncmp(watch.error.message, "Not enough memory for the messages (", 36) == 0);
    EXPECT_FALSE(watch.radio.is_held_by_app() || watch.mesh.radio.is_on);
    EXPECT_EQ(watch.heap.held(), 0u);
    watch.heap.large_blocks = SIZE_MAX;
    EXPECT_TRUE(watch.open_app());
}

/* "Open this app again", says the app. */
TEST(mesh_app_starts_a_broken_radio_again_when_it_opens)
{
    for (const char *settings : { "{\"silent\":true}", "{\"silent\":true,\"keep_listening\":true}" }) {
        Watch watch(settings);
        watch.run(A_MOMENT_MS);
        watch.open_app();
        watch.mesh.radio.events.push_back(LoraEvent::Broken);
        watch.run(SharedNode::TRY_AGAIN_MS * 2);
        EXPECT_FALSE(watch.node.is_listening());
        watch.close_app();
        watch.open_app();
        EXPECT_TRUE(watch.node.is_listening());
    }
    Watch watch;
    watch.run(A_MOMENT_MS);
    watch.mesh.radio.events.push_back(LoraEvent::Broken);
    watch.run(1000);
    watch.open_app();
    EXPECT_TRUE(watch.node.is_listening());
}

TEST(mesh_radio_that_broke_in_the_app_is_started_again_after_it)
{
    Watch watch;
    watch.open_app();
    watch.mesh.radio.events.push_back(LoraEvent::Broken);
    watch.run(1000);
    watch.close_app();
    watch.run(A_MOMENT_MS);
    EXPECT_TRUE(watch.node.is_listening());
}

/* The app shows what it can; without it the node would answer those who are ignored. */
TEST(mesh_app_opens_without_the_history_and_the_node_does_not_go_on_then)
{
    Watch watch;
    watch.mesh.history_file.is_damaged = true;
    watch.mesh.history_file.can_be_set_aside = false;
    EXPECT_TRUE(watch.open_app());
    EXPECT_FALSE(watch.node.session().knows_history());
    watch.close_app();
    EXPECT_FALSE(watch.mesh.radio.is_on);
    watch.run(A_MOMENT_MS);
    EXPECT_FALSE(watch.node.is_listening());
}

/* It is not known whether a person wants it, so it is looked up again. */
TEST(mesh_app_that_cannot_read_the_settings_does_not_end_keep_listening)
{
    Watch watch;
    watch.run(500);                                     /* by now it was looked up once */
    watch.mesh.settings_file.has_no_memory = true;
    watch.open_app();
    watch.mesh.settings_file.has_no_memory = false;
    EXPECT_FALSE(watch.node.session().known_listening().has_value());
    watch.close_app();
    watch.run(A_MOMENT_MS);
    EXPECT_TRUE(watch.node.is_listening());
    watch.open_app();
    EXPECT_TRUE(watch.node.session().knows_settings());
}

/* It would fall asleep on them, and nothing wakes it before they are too old. */
TEST(mesh_that_keeps_listening_stays_awake_until_what_waits_is_sent)
{
    Watch watch;
    watch.open_app();
    watch.mesh.radio.is_busy = true;
    watch.node.session().send_text(PUBLIC_CHANNEL, "Hello");
    watch.close_app();
    EXPECT_TRUE(watch.node.must_stay_awake());
    watch.run(1000);
    EXPECT_TRUE(watch.node.must_stay_awake());
    watch.mesh.radio.is_busy = false;
    watch.run(SharedNode::FINISHES_WITHIN_MS - 2000);
    EXPECT_EQ(watch.mesh.radio.sent.size(), 1u);
    EXPECT_TRUE(watch.node.is_listening() && !watch.node.must_stay_awake());
    watch.open_app();
    watch.mesh.radio.is_busy = true;
    watch.node.session().send_text(PUBLIC_CHANNEL, "Hello?");
    watch.close_app();
    watch.run(SharedNode::FINISHES_WITHIN_MS);
    EXPECT_TRUE(watch.node.is_listening() && !watch.node.must_stay_awake());    /* not for ever */
}

/* Each start of a radio that does not answer holds up everybody. */
TEST(mesh_app_starts_a_radio_that_refuses_once_each_time_it_opens)
{
    Watch watch("");
    watch.mesh.radio.can_start = false;
    for (const int starts : { 1, 2 }) {
        EXPECT_TRUE(watch.open_app());
        watch.run(1000);
        EXPECT_EQ(watch.mesh.radio.starts, starts);
        watch.close_app();
    }
}

/* While the app is open it tells the person itself. */
TEST(mesh_app_hears_of_new_texts_and_the_notice_only_without_it)
{
    struct : NewTexts {
        void heard(const Message &message, const NodeNames &) override { texts += message.text; }
        std::string texts;
    } app;
    Watch watch;
    watch.run(A_MOMENT_MS);
    watch.open_app();
    {
        const NewTextsToAll::Listener listener(watch.node.new_texts(), app);
        watch.hear(1, "Hello");
        watch.run(1000);
        EXPECT_EQ(app.texts, "Hello");
        EXPECT_EQ(watch.shown, "");
    }
    watch.close_app();
    watch.hear(2, "Again");
    watch.run(1000);
    EXPECT_EQ(app.texts, "Hello");
    EXPECT_EQ(watch.shown, "Node c3d4|Again\n");
}

TEST(mesh_saves_what_was_heard_and_read_in_the_open_app_before_the_watch_goes_off)
{
    Watch watch("");
    watch.open_app();
    watch.hear(1, "Hello");
    watch.run(1000);
    watch.node.save();
    const std::string unread = watch.mesh.history_file.text;
    EXPECT_TRUE(unread.find("Hello") != std::string::npos);
    watch.node.session().mark_read(PUBLIC_CHANNEL);
    watch.node.save();
    EXPECT_TRUE(watch.mesh.history_file.text != unread);
}

TEST(mesh_app_tells_that_the_history_was_lost_without_it)
{
    Watch watch;
    watch.mesh.history_file.is_damaged = true;
    watch.run(A_MOMENT_MS);
    EXPECT_TRUE(watch.node.is_listening());
    watch.open_app();
    EXPECT_TRUE(watch.node.session().has_lost_history());
    watch.node.session().lost_history_was_told();
    watch.close_app();
    watch.open_app();
    EXPECT_FALSE(watch.node.session().has_lost_history());
}
#endif
