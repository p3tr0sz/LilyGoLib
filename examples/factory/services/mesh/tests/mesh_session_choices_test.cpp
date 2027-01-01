#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  mesh_session_choices_test.cpp
 * @brief A person decides whether the watch answers at all, and whom it does not listen to.
 */
#include "services/mesh/node_info.h"
#include "fake_mesh.h"
#include "tools/host_test.h"

using namespace mesh;

static constexpr uint32_t TEXT = 1, NODE_INFO = 4, HOUR_MS = 60 * 60 * 1000;
static constexpr NodeNumber ANNA = 0xa1b2c3d4, BEN = 0x0badcafe;

/* A text to everybody, one to this watch that is to be confirmed, and a question for its name. */
static void talk_to(FakeMesh &mesh, MeshSession &session, NodeNumber from, uint32_t id)
{
    uint8_t info[100];
    const size_t size = write_own_node_info(from, names_from("Anna", "AN", 1), info, sizeof(info));
    mesh.radio.hear(packet_of(from, id, { TEXT, "Hello", false, 0 }));
    run(session, 3000);
    mesh.radio.hear(wanting_confirmation(packet_of(from, id + 1, { TEXT, "Psst", false, 0 }, session.number())));
    run(session, 3000);
    mesh.radio.hear(packet_of(from, id + 2, { NODE_INFO, { reinterpret_cast<char *>(info), size }, true, 0 }, session.number()));
    run(session, 3000);
}

TEST(mesh_silent_watch_sends_only_what_a_person_writes)
{
    FakeMesh mesh;
    mesh.settings_file.text = "{\"silent\":true}";
    auto session = mesh.open();
    EXPECT_TRUE(session->radio_state() == RadioState::Silent);
    run(*session, 4 * HOUR_MS);
    talk_to(mesh, *session, ANNA, 1);
    session->rename("Anna", "AN");
    run(*session, 10000);
    EXPECT_TRUE(mesh.radio.sent.empty());
    EXPECT_EQ(session->messages().count(), 2u);
    session->send_text(PUBLIC_CHANNEL, "Hello");
    run(*session, 10000);
    EXPECT_EQ(mesh.radio.sent.size(), 1u);
    EXPECT_TRUE(session->set_presence(Presence::Announced));
    run(*session, 10000);
    EXPECT_EQ(mesh.radio.sent.size(), 2u);
}

TEST(mesh_watch_that_becomes_silent_drops_what_nobody_asked_for)
{
    FakeMesh mesh;
    auto session = mesh.open();
    mesh.radio.is_busy = true;
    run(*session, 1000);
    session->send_text(PUBLIC_CHANNEL, "Hello");
    EXPECT_TRUE(session->set_presence(Presence::Silent));
    mesh.radio.is_busy = false;
    run(*session, 60000);
    EXPECT_EQ(mesh.radio.sent.size(), 1u);
    const auto packet = opened(mesh.radio.sent[0]);
    EXPECT_TRUE(packet && packet->data.port == TEXT);
    session.reset();
    EXPECT_TRUE(mesh.open()->presence() == Presence::Silent);
}

TEST(mesh_watch_whose_settings_cannot_be_read_is_silent)
{
    FakeMesh mesh;
    mesh.settings_file.is_damaged = true;
    auto session = mesh.open();
    EXPECT_TRUE(session->presence() == Presence::Silent);
    session = mesh.open();
    EXPECT_TRUE(session->presence() == Presence::Silent);           /* nobody has said anything else */
    run(*session, 10000);
    EXPECT_TRUE(mesh.radio.sent.empty());
    EXPECT_TRUE(session->set_presence(Presence::Announced));
    session = mesh.open();
    EXPECT_TRUE(session->presence() == Presence::Announced);
    const std::string before = mesh.settings_file.text;
    mesh.settings_file.has_no_memory = true;
    session = mesh.open();
    mesh.settings_file.has_no_memory = false;
    EXPECT_TRUE(session->presence() == Presence::Silent);
    EXPECT_FALSE(session->set_presence(Presence::Silent));
    EXPECT_EQ(mesh.settings_file.text, before);
}

/* As when there was no memory to open it: it may be a good one. */
TEST(mesh_settings_that_cannot_be_opened_are_not_written_over)
{
    FakeMesh mesh;
    mesh.settings_file.text = "{\"silent\":true}";
    mesh.settings_file.is_damaged = true;
    mesh.settings_file.can_be_set_aside = false;
    auto session = mesh.open();
    EXPECT_TRUE(session->presence() == Presence::Silent);
    EXPECT_FALSE(session->rename("Anna", "AN"));
    EXPECT_EQ(mesh.settings_file.text, "{\"silent\":true}");
}

TEST(mesh_ignored_node_is_neither_shown_nor_answered)
{
    FakeMesh mesh;
    auto session = mesh.open();
    run(*session, OwnName::NOT_AGAIN_MS + 10000);
    mesh.radio.hear(packet_of(ANNA, 100, { TEXT, "Before", false, 0 }));
    mesh.radio.hear(packet_of(BEN, 100, { TEXT, "Ben", false, 0 }));
    run(*session, 3000);
    EXPECT_TRUE(session->ignore(ANNA) == Kept::Yes);
    mesh.radio.sent.clear();
    talk_to(mesh, *session, ANNA, 1);
    EXPECT_TRUE(mesh.radio.sent.empty());
    ShownMessages shown;
    EXPECT_EQ(session->shown_messages(PUBLIC_CHANNEL, shown), 1u);
    EXPECT_STREQ(shown[0]->text, "Ben");
    session = nullptr;
    session = mesh.open();
    EXPECT_TRUE(session->nodes().is_ignored(ANNA));
    EXPECT_TRUE(session->listen_to(ANNA) == Kept::Yes);
    EXPECT_EQ(session->shown_messages(PUBLIC_CHANNEL, shown), 2u);
    talk_to(mesh, *session, ANNA, 1);
    EXPECT_EQ(session->shown_messages(PUBLIC_CHANNEL, shown), 4u);
    EXPECT_FALSE(mesh.radio.sent.empty());
}

TEST(mesh_node_that_becomes_ignored_does_not_get_the_answer_that_waits)
{
    FakeMesh mesh;
    auto session = mesh.open();
    run(*session, 10000);
    mesh.radio.sent.clear();
    mesh.radio.is_busy = true;
    mesh.radio.hear(wanting_confirmation(packet_of(ANNA, 1, { TEXT, "Psst", false, 0 }, session->number())));
    mesh.radio.hear(packet_of(BEN, 1, { TEXT, "Hello", false, 0 }));
    run(*session, 100);
    session->ignore(BEN);
    session->ignore(ANNA);
    mesh.radio.is_busy = false;
    run(*session, 60000);
    EXPECT_TRUE(mesh.radio.sent.empty());
}

TEST(mesh_node_gets_its_answer_when_another_one_becomes_ignored)
{
    FakeMesh mesh;
    auto session = mesh.open();
    run(*session, OwnName::NOT_AGAIN_MS);
    mesh.radio.hear(packet_of(BEN, 1, { TEXT, "Hello", false, 0 }));
    run(*session, 10000);
    mesh.radio.sent.clear();
    mesh.radio.is_busy = true;
    mesh.radio.hear(wanting_confirmation(packet_of(ANNA, 1, { TEXT, "Psst", false, 0 }, session->number())));
    run(*session, 100);
    session->ignore(BEN);
    mesh.radio.is_busy = false;
    run(*session, 60000);
    EXPECT_EQ(mesh.radio.sent.size(), 1u);
}

TEST(mesh_node_that_cannot_be_ignored_or_kept_is_told)
{
    FakeMesh mesh;
    auto session = mesh.open();
    EXPECT_TRUE(session->ignore(ANNA) == Kept::Unknown);
    for (NodeNumber number = 1000; number <= 1000 + NodeList::MOST_IGNORED; number++) {
        mesh.radio.hear(packet_of(number, 1, { TEXT, "Hello", false, 0 }));
        run(*session, 100);
        EXPECT_TRUE(session->ignore(number) == (number < 1000 + NodeList::MOST_IGNORED ? Kept::Yes : Kept::TooMany));
    }
    mesh.radio.hear(packet_of(ANNA, 1, { TEXT, "Hello", false, 0 }));
    run(*session, 100);
    session->listen_to(1000);
    mesh.history_file.can_write = false;
    EXPECT_TRUE(session->ignore(ANNA) == Kept::NotSaved);
}

TEST(mesh_person_can_announce_the_watch_once_a_minute_even_a_silent_one)
{
    FakeMesh mesh;
    mesh.settings_file.text = "{\"silent\":true}";
    auto session = mesh.open();
    EXPECT_TRUE(session->announce() == SendResult::Queued);
    EXPECT_TRUE(session->announce() == SendResult::TooSoon);
    run(*session, MeshSession::ANNOUNCED_EVERY_MS);
    EXPECT_EQ(mesh.radio.sent.size(), 1u);
    const auto packet = opened(mesh.radio.sent[0]);
    EXPECT_TRUE(packet && packet->header.to == EVERYBODY && packet->data.port == NODE_INFO && packet->data.wants_response);
    EXPECT_TRUE(session->announce() == SendResult::Queued);
}

TEST(mesh_announced_watch_does_not_say_its_name_again_by_itself)
{
    FakeMesh mesh;
    auto session = mesh.open();
    run(*session, 10000);
    session->announce();
    run(*session, 10000);
    session->rename("Anna", "AN");
    session->announce();
    run(*session, 2 * HOUR_MS);
    EXPECT_EQ(mesh.radio.sent.size(), 3u);
}

TEST(mesh_watch_without_a_radio_cannot_be_announced)
{
    FakeMesh mesh;
    mesh.radio.can_start = false;
    EXPECT_TRUE(mesh.open()->announce() == SendResult::RadioIsOff);
}
TEST(mesh_who_is_ignored_on_the_watch_is_saved_at_once)
{
    FakeMesh mesh;
    const auto session = mesh.open();
    mesh.radio.hear(packet_of(ANNA, 1, { TEXT, "Hi", false, 0 }));
    run(*session, 100);
    const int writes = mesh.history_file.writes;
    session->ignore(ANNA);
    EXPECT_EQ(mesh.history_file.writes, writes + 1);
    session->listen_to(ANNA);
    EXPECT_EQ(mesh.history_file.writes, writes + 2);
}

#endif
