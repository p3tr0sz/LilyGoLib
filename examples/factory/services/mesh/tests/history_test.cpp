#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  history_test.cpp
 * @brief When the history is written, and when it must not be.
 */
#include "services/mesh/history.h"

#include "fake_mesh.h"
#include "tools/host_test.h"

using namespace mesh;

static void add_message(History &history)
{
    history.messages.add(Conversation::message(PUBLIC_CHANNEL, 10, 1, 0, Delivery::Heard, "Hello"));
    history.message_changed();
}

TEST(mesh_history_waits_for_more_before_it_writes)
{
    FakeMesh mesh;
    History history(mesh.memory, mesh.history_file, mesh_test_clock);
    history.load();
    s_mesh_test_ms += 2 * History::SAVED_EVERY_MS;
    history.tick();
    EXPECT_EQ(mesh.history_file.writes, 0);
    add_message(history);
    history.tick();
    EXPECT_EQ(mesh.history_file.writes, 1);
    add_message(history);
    history.tick();
    EXPECT_EQ(mesh.history_file.writes, 1);
    s_mesh_test_ms += History::SAVED_EVERY_MS;
    history.tick();
    EXPECT_EQ(mesh.history_file.writes, 2);
}

TEST(mesh_history_that_could_not_be_read_is_not_overwritten)
{
    FakeMesh mesh;
    mesh.history_file.text = "node\t0000000a\t0\t0\t0\t0\t1\tA\tAnna\n";
    mesh.history_file.has_no_memory = true;
    History history(mesh.memory, mesh.history_file, mesh_test_clock);
    history.load();
    mesh.history_file.has_no_memory = false;
    add_message(history);
    history.save_now();
    EXPECT_EQ(mesh.history_file.writes, 0);
}

TEST(mesh_history_in_a_damaged_file_is_set_aside_before_a_new_one_is_written)
{
    FakeMesh mesh;
    mesh.history_file.is_damaged = true;
    mesh.history_file.can_be_set_aside = false;
    History history(mesh.memory, mesh.history_file, mesh_test_clock);
    history.load();
    add_message(history);
    history.save_now();
    EXPECT_EQ(mesh.history_file.writes, 0);
    mesh.history_file.can_be_set_aside = true;
    history.load();
    add_message(history);
    history.save_now();
    EXPECT_EQ(mesh.history_file.writes, 1);
}

TEST(mesh_history_that_could_not_be_written_is_tried_again_at_the_end)
{
    FakeMesh mesh;
    History history(mesh.memory, mesh.history_file, mesh_test_clock);
    history.load();
    add_message(history);
    mesh.history_file.can_write = false;
    history.save_now();
    EXPECT_TRUE(mesh.history_file.text.empty());
    mesh.history_file.can_write = true;
    history.save_now();
    EXPECT_FALSE(mesh.history_file.text.empty());
}

TEST(mesh_history_without_news_is_not_written)
{
    FakeMesh mesh;
    History history(mesh.memory, mesh.history_file, mesh_test_clock);
    history.load();
    history.save_now();
    EXPECT_EQ(mesh.history_file.writes, 0);
    history.nodes.heard(10);
    history.node_changed();
    s_mesh_test_ms += 2 * History::SAVED_EVERY_MS;
    history.tick();
    EXPECT_EQ(mesh.history_file.writes, 0);
    history.save_now();
    EXPECT_EQ(mesh.history_file.writes, 1);
}

TEST(mesh_history_without_memory_to_write_goes_on)
{
    FakeMesh mesh;
    History history(mesh.memory, mesh.history_file, mesh_test_clock);
    history.load();
    mesh.history_file.has_no_memory = true;
    add_message(history);
    history.save_now();
    EXPECT_EQ(history.messages.count(), 1u);
}
#endif
