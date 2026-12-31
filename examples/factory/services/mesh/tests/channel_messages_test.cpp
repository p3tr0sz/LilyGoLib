#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  channel_messages_test.cpp
 * @brief Which messages a channel shows, how many of them are new, and that this is kept.
 */
#include "services/mesh/channel_messages.h"

#include "fake_mesh.h"
#include "tools/host_test.h"

using namespace mesh;

static constexpr uint32_t TEXT = 1;
static constexpr ChannelNumber HILLS = 1;
static constexpr NodeNumber ANNA = 0xa1b2c3d4, BEN = 0x0badcafe;

static void hear(FakeMesh &mesh, MeshSession &session, NodeNumber from, uint32_t id, const char *text)
{
    mesh.radio.hear(packet_of(from, id, { TEXT, text, false, 0 }));
    run(session, 100);
}

TEST(mesh_channel_shows_and_counts_only_its_own_messages)
{
    FakeMesh mesh;
    History history(mesh.memory, mesh.history_file, mesh_test_clock);
    history.messages.add(Conversation::message(PUBLIC_CHANNEL, ANNA, 1, 0, Delivery::Heard, "To everybody"));
    history.messages.add(Conversation::message(HILLS, ANNA, 2, 0, Delivery::Heard, "One"));
    history.messages.add(Conversation::message(HILLS, BEN, 1, 0, Delivery::Heard, "Two"));
    ShownMessages shown;
    EXPECT_EQ(shown_messages(HILLS, history, shown), 2u);
    EXPECT_STREQ(shown[0]->text, "Two");
    EXPECT_STREQ(shown[1]->text, "One");
    EXPECT_EQ(new_messages(HILLS, history), 2u);
    history.messages.mark_read(HILLS);
    EXPECT_EQ(new_messages(HILLS, history), 0u);
    EXPECT_EQ(new_messages(PUBLIC_CHANNEL, history), 1u);
}

TEST(mesh_messages_of_an_ignored_node_do_not_count_as_new)
{
    FakeMesh mesh;
    auto session = mesh.open();
    hear(mesh, *session, ANNA, 1, "Spam");
    hear(mesh, *session, BEN, 1, "Hello");
    EXPECT_EQ(session->new_messages(PUBLIC_CHANNEL), 2u);
    session->ignore(ANNA);
    EXPECT_EQ(session->new_messages(PUBLIC_CHANNEL), 1u);
    session->mark_read(PUBLIC_CHANNEL);
    session->listen_to(ANNA);
    EXPECT_EQ(session->new_messages(PUBLIC_CHANNEL), 0u);       /* they came before the page was open */
}

TEST(mesh_own_messages_are_not_new)
{
    FakeMesh mesh;
    auto session = mesh.open();
    session->send_text(PUBLIC_CHANNEL, "Hello");
    run(*session, 10000);
    EXPECT_EQ(session->new_messages(PUBLIC_CHANNEL), 0u);
}

TEST(mesh_what_was_read_is_kept_within_a_minute)
{
    FakeMesh mesh;
    auto session = mesh.open();
    hear(mesh, *session, ANNA, 1, "Hello");
    run(*session, History::SAVED_EVERY_MS);
    const int writes = mesh.history_file.writes;
    const uint32_t version = session->messages_version();
    session->mark_read(PUBLIC_CHANNEL);
    EXPECT_TRUE(session->messages_version() != version);
    run(*session, History::SAVED_EVERY_MS);
    EXPECT_EQ(mesh.history_file.writes, writes + 1);
    EXPECT_TRUE(mesh.history_file.text.find("\t0\t0\t0\tHello\n") != std::string::npos);
}

TEST(mesh_reading_a_channel_without_news_changes_nothing)
{
    FakeMesh mesh;
    auto session = mesh.open();
    hear(mesh, *session, ANNA, 1, "Hello");
    session->mark_read(PUBLIC_CHANNEL);
    run(*session, History::SAVED_EVERY_MS);
    const int writes = mesh.history_file.writes;
    const uint32_t version = session->messages_version();
    session->mark_read(PUBLIC_CHANNEL);
    run(*session, 2 * History::SAVED_EVERY_MS);
    EXPECT_EQ(session->messages_version(), version);
    EXPECT_EQ(mesh.history_file.writes, writes);
}
#endif
