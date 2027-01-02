#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  shared_node_test.cpp
 * @brief The one node of the watch without its app: when it listens, whom it gives way to, and what it does while the watch sleeps.
 */
#include "watch_with_node.h"

using namespace mesh;

TEST(mesh_listens_without_its_app_and_tells_who_wrote)
{
    Watch watch;
    watch.run(A_MOMENT_MS);
    EXPECT_TRUE(watch.node.is_listening() && watch.hold.is_held() && watch.mesh.radio.is_on);
    watch.hear(1, "Hello");
    watch.run(1000);
    EXPECT_EQ(watch.shown, "Node c3d4|Hello\n");
}

TEST(mesh_does_not_listen_without_its_app_unless_a_person_wants_it)
{
    for (const char *settings : { "", "{}", "{\"keep_listening\":false}" }) {
        Watch watch(settings);
        watch.run(A_MOMENT_MS);
        EXPECT_FALSE(watch.node.is_listening() || watch.hold.is_held() || watch.mesh.radio.is_on || watch.node.must_stay_awake());
        EXPECT_FALSE(watch.node.is_needed_asleep());
        watch.other.take(&watch.error);
        watch.run(1000);
        EXPECT_FALSE(watch.node.is_waiting_for_radio() || watch.node.must_stay_awake());
    }
    Watch without_radio("{\"keep_listening\":true}", false);
    EXPECT_FALSE(without_radio.node.must_stay_awake());
    without_radio.run(A_MOMENT_MS);
    EXPECT_FALSE(without_radio.node.is_listening());
}

TEST(mesh_gives_way_to_whoever_wants_the_radio_and_goes_on_afterwards)
{
    Watch watch;
    watch.run(A_MOMENT_MS);
    EXPECT_TRUE(watch.other.take(&watch.error));
    EXPECT_FALSE(watch.node.is_listening() || watch.hold.is_held() || watch.mesh.radio.is_on);
    watch.run(60000);
    EXPECT_FALSE(watch.node.is_listening());
    EXPECT_TRUE(watch.node.is_waiting_for_radio() && watch.node.must_stay_awake());
    watch.other.give_back();
    watch.run(1000);
    EXPECT_FALSE(watch.node.is_listening());            /* another app may be about to open */
    EXPECT_TRUE(watch.node.must_stay_awake());
    watch.run(A_MOMENT_MS);
    EXPECT_TRUE(watch.node.is_listening());
    EXPECT_FALSE(watch.node.must_stay_awake());
}

TEST(mesh_waits_for_whoever_has_the_radio_from_the_start)
{
    Watch watch;
    EXPECT_TRUE(watch.node.must_stay_awake());
    watch.run(500);
    EXPECT_TRUE(watch.other.take(&watch.error));
    watch.run(1000);
    EXPECT_TRUE(watch.node.is_waiting_for_radio());
}

/* It would end what the desktop does. */
TEST(mesh_does_not_ask_others_for_the_radio)
{
    Watch watch;
    EXPECT_TRUE(watch.other.take(&watch.error));
    watch.run(60000);
    EXPECT_TRUE(watch.other.is_held());
}

TEST(mesh_radio_that_does_not_start_or_breaks_is_tried_again_much_later)
{
    Watch watch;
    watch.mesh.radio.can_start = false;
    watch.run(60000);
    EXPECT_FALSE(watch.node.is_listening());
    watch.mesh.radio.can_start = true;
    watch.run(60000);
    EXPECT_FALSE(watch.node.is_listening());
    watch.run(SharedNode::TRY_AGAIN_MS);
    EXPECT_TRUE(watch.node.is_listening());
    watch.mesh.radio.events.push_back(LoraEvent::Broken);
    watch.run(60000);
    EXPECT_FALSE(watch.node.is_listening());
    EXPECT_TRUE(watch.other.take(&watch.error));
    EXPECT_FALSE(watch.hold.is_held());
    watch.other.give_back();
    watch.run(A_MOMENT_MS);
    EXPECT_TRUE(watch.node.is_listening());
    EXPECT_TRUE(watch.heap.held() > 0);
    watch.node.give_way();
    EXPECT_EQ(watch.heap.held(), 0u);
}

TEST(mesh_without_memory_is_tried_again_later)
{
    Watch watch;
    watch.mesh.settings_file.has_no_memory = true;
    watch.run(A_MOMENT_MS);
    watch.mesh.settings_file.has_no_memory = false;
    watch.heap.large_blocks = 0;
    watch.run(SharedNode::TRY_AGAIN_MS + A_MOMENT_MS);
    EXPECT_FALSE(watch.node.is_listening() || watch.hold.is_held());
    watch.heap.large_blocks = SIZE_MAX;
    watch.run(SharedNode::TRY_AGAIN_MS + A_MOMENT_MS);
    EXPECT_TRUE(watch.node.is_listening());
}

TEST(mesh_saves_what_was_heard_before_the_watch_goes_off)
{
    Watch watch;
    watch.node.save();
    watch.run(A_MOMENT_MS);
    watch.hear(1, "Hello");
    watch.run(1000);
    watch.node.save();
    EXPECT_TRUE(watch.mesh.history_file.text.find("Hello") != std::string::npos);
}

TEST(mesh_without_its_app_tells_nothing_of_an_ignored_node_and_each_text_once)
{
    Watch watch;
    watch.ignore_anna();
    watch.run(A_MOMENT_MS);
    watch.hear(501, "More spam");
    watch.mesh.radio.hear(packet_of(0x1234, 502, { TEXT, "Hello", false, 0 }));
    watch.mesh.radio.hear(packet_of(0x1234, 502, { TEXT, "Hello", false, 0 }, EVERYBODY, 2));
    watch.run(1000);
    EXPECT_EQ(watch.shown, "Node 1234|Hello\n");
}

/* It would not know who is ignored. */
TEST(mesh_does_not_listen_without_its_app_while_the_history_cannot_be_read)
{
    for (const bool has_no_memory : { true, false }) {
        Watch watch;
        watch.ignore_anna();
        FakeFile &file = watch.mesh.history_file;
        file.has_no_memory = has_no_memory;
        file.is_damaged = !has_no_memory;
        file.can_be_set_aside = false;
        watch.run(A_MOMENT_MS);
        EXPECT_FALSE(watch.node.is_listening() || watch.hold.is_held());
        file.has_no_memory = file.is_damaged = false;
        watch.run(SharedNode::TRY_AGAIN_MS + A_MOMENT_MS);
        EXPECT_TRUE(watch.node.is_listening());
        watch.hear(501, "More spam");
        watch.run(1000);
        EXPECT_EQ(watch.shown, "");
        watch.node.give_way();
        EXPECT_FALSE(watch.mesh.open()->has_lost_history());
    }
}

TEST(mesh_whose_settings_cannot_be_read_looks_again_later)
{
    Watch watch;
    watch.mesh.settings_file.is_damaged = true;
    watch.run(A_MOMENT_MS);
    EXPECT_FALSE(watch.node.is_listening());
    watch.mesh.settings_file.is_damaged = false;
    watch.run(SharedNode::TRY_AGAIN_MS + A_MOMENT_MS);
    EXPECT_TRUE(watch.node.is_listening());
}

TEST(mesh_asleep_wakes_the_watch_only_for_a_text)
{
    Watch watch;
    watch.run(A_MOMENT_MS);
    EXPECT_TRUE(watch.node.sleeps_on());
    watch.mesh.radio.hear(packet_of(ANNA, 1, { 67, "x", false, 0 }));
    EXPECT_TRUE(watch.node.sleeps_on());
    watch.hear(2, "Hello");
    EXPECT_FALSE(watch.node.sleeps_on());
    EXPECT_TRUE(watch.shown.empty());                   /* that needs the display, which is still off */
    watch.run(100);
    EXPECT_EQ(watch.shown, "Node c3d4|Hello\n");
    watch.has_room = false;
    watch.hear(3, "Nobody has closed the first one");
    EXPECT_TRUE(watch.node.sleeps_on());
}

/* The card has no power then. */
TEST(mesh_asleep_writes_no_file)
{
    Watch watch;
    watch.run(A_MOMENT_MS);
    watch.has_room = false;
    watch.hear(1, "Hello");
    watch.node.sleeps_on();
    Watch::wait(History::SAVED_EVERY_MS);
    watch.node.sleeps_on();
    EXPECT_EQ(watch.mesh.history_file.writes, 0);
    watch.run(100);
    EXPECT_EQ(watch.mesh.history_file.writes, 1);
}

TEST(mesh_asleep_answers_before_it_sleeps_on)
{
    Watch watch("{\"silent\":false,\"keep_listening\":true}");
    watch.run(A_MOMENT_MS + 10000);
    watch.mesh.radio.sent.clear();
    const NodeNumber own = node_number(TEST_MAC);
    watch.mesh.radio.hear(wanting_confirmation(packet_of(ANNA, 1, { 67, "x", false, 0 }, own)));
    EXPECT_TRUE(watch.node.sleeps_on());
    EXPECT_EQ(watch.mesh.radio.sent.size(), 1u);
}

TEST(mesh_asleep_does_not_wait_for_a_busy_channel_for_ever)
{
    Watch watch("{\"silent\":false,\"keep_listening\":true}");
    watch.mesh.radio.is_busy = true;
    watch.run(A_MOMENT_MS);
    const uint32_t began_at_ms = s_mesh_test_ms;
    EXPECT_TRUE(watch.node.sleeps_on());
    EXPECT_TRUE(s_mesh_test_ms - began_at_ms <= SharedNode::LONGEST_WORK_ASLEEP_MS + 1000);
}

TEST(mesh_asleep_with_a_broken_radio_does_not_wake_anybody)
{
    Watch watch;
    watch.run(A_MOMENT_MS);
    watch.mesh.radio.events.push_back(LoraEvent::Broken);
    watch.mesh.radio.can_start = false;
    EXPECT_TRUE(watch.node.sleeps_on());
    EXPECT_FALSE(watch.node.is_listening());
    watch.sleep(60);
    EXPECT_FALSE(watch.node.is_listening());
    watch.mesh.radio.can_start = true;
    watch.sleep(20);
    EXPECT_TRUE(watch.node.is_listening());
    watch.hear(1, "Hello");
    EXPECT_FALSE(watch.node.sleeps_on());
}

TEST(shared_node_is_there_for_a_phone_without_keep_listening)
{
    Watch watch("{\"silent\":true}");
    watch.run(A_MOMENT_MS);
    EXPECT_TRUE(watch.node.session_for_phone() == nullptr);
    watch.node.want_for_phone();
    watch.run(A_MOMENT_MS);
    EXPECT_TRUE(watch.node.session_for_phone() != nullptr);
    EXPECT_FALSE(watch.node.is_needed_asleep());
    watch.node.phone_has_gone();
    watch.run(100);
    EXPECT_TRUE(watch.node.session_for_phone() == nullptr);
}

TEST(shared_node_takes_the_radio_from_nobody_for_a_phone)
{
    Watch watch("{\"silent\":true}");
    EXPECT_TRUE(watch.other.take(nullptr));
    watch.node.want_for_phone();
    watch.run(A_MOMENT_MS);
    EXPECT_TRUE(watch.node.session_for_phone() == nullptr);
    watch.other.give_back();
    watch.run(A_MOMENT_MS);
    EXPECT_TRUE(watch.node.session_for_phone() != nullptr);
    EXPECT_TRUE(watch.other.take(nullptr));
    EXPECT_TRUE(watch.node.session_for_phone() == nullptr);
    watch.other.give_back();
}

TEST(shared_node_is_another_one_for_the_phone_after_it_was_closed)
{
    Watch watch("{\"silent\":true}");
    watch.node.want_for_phone();
    watch.run(A_MOMENT_MS);
    const uint32_t count = watch.node.opened_count();
    watch.open_app();
    watch.close_app();
    EXPECT_EQ(watch.node.opened_count(), count);
    watch.node.give_way();
    watch.run(A_MOMENT_MS);
    EXPECT_EQ(watch.node.opened_count(), count + 1);
}

TEST(shared_node_sends_what_the_phone_wrote_before_it_went)
{
    Watch watch("{\"silent\":true}");
    watch.node.want_for_phone();
    watch.run(A_MOMENT_MS);
    watch.node.session_for_phone()->send_text_as(500, PUBLIC_CHANNEL, "Bye");
    watch.node.phone_has_gone();
    EXPECT_TRUE(watch.node.session_for_phone() != nullptr);
    watch.run(SharedNode::FINISHES_WITHIN_MS);
    EXPECT_EQ(watch.mesh.radio.sent.size(), size_t{ 1 });
    EXPECT_TRUE(watch.node.session_for_phone() == nullptr);
}

TEST(shared_node_stays_with_the_open_app_when_the_phone_goes)
{
    Watch watch("{\"silent\":true}");
    watch.node.want_for_phone();
    watch.run(A_MOMENT_MS);
    watch.open_app();
    watch.node.phone_has_gone();
    watch.run(SharedNode::FINISHES_WITHIN_MS + 1000);
    EXPECT_TRUE(watch.node.session_for_phone() != nullptr);
}

TEST(shared_node_does_not_keep_the_watch_awake_for_a_phone_that_waits_for_the_radio)
{
    Watch watch("{\"silent\":true}");
    watch.node.want_for_phone();
    watch.run(A_MOMENT_MS);
    EXPECT_TRUE(watch.other.take(nullptr));
    watch.run(1000);
    EXPECT_FALSE(watch.node.must_stay_awake());
    watch.other.give_back();
}

/* The phone is still connected, and nobody wants the node while the watch sleeps. */
TEST(shared_node_keeps_the_watch_awake_until_the_text_of_the_phone_is_sent)
{
    Watch watch("{\"silent\":true}");
    watch.node.want_for_phone();
    watch.run(A_MOMENT_MS);
    EXPECT_FALSE(watch.node.must_stay_awake());
    watch.node.session_for_phone()->send_text_as(500, PUBLIC_CHANNEL, "Hello");
    EXPECT_TRUE(watch.node.must_stay_awake());
    watch.run(SharedNode::FINISHES_WITHIN_MS);
    EXPECT_EQ(watch.mesh.radio.sent.size(), size_t{ 1 });
    EXPECT_FALSE(watch.node.must_stay_awake());
}

TEST(shared_node_does_not_keep_the_watch_awake_for_ever_when_the_phone_writes_on_a_busy_channel)
{
    Watch watch("{\"silent\":true}");
    watch.node.want_for_phone();
    watch.run(A_MOMENT_MS);
    watch.mesh.radio.is_busy = true;
    watch.node.session_for_phone()->send_text_as(500, PUBLIC_CHANNEL, "Hello");
    watch.run(SharedNode::FINISHES_WITHIN_MS / 2);
    EXPECT_TRUE(watch.node.must_stay_awake());
    watch.run(SharedNode::FINISHES_WITHIN_MS);
    EXPECT_FALSE(watch.node.must_stay_awake());
    watch.mesh.radio.is_busy = false;
    watch.run(SharedNode::FINISHES_WITHIN_MS);
    EXPECT_EQ(watch.mesh.radio.sent.size(), size_t{ 1 });
    watch.node.session_for_phone()->send_text_as(501, PUBLIC_CHANNEL, "Another one");
    EXPECT_TRUE(watch.node.must_stay_awake());
}

#endif
