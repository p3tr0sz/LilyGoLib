#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  background_mesh_test.cpp
 * @brief The node while its app is closed: when it listens, whom it gives way to, and what it does while the watch sleeps.
 */
#include "services/mesh/background_mesh.h"

#include "core/app/tests/fake_heap.h"
#include "fake_mesh.h"
#include "tools/host_test.h"

#include <string>

using namespace mesh;

static constexpr uint32_t TEXT = 1;
static constexpr NodeNumber ANNA = 0xa1b2c3d4;

namespace {

struct Watch;
Watch *s_watch = nullptr;       /* what the node is handed are functions without an argument */

/* With somebody else who wants the radio: `other` stands for an app or the desktop. */
struct Watch {
    explicit Watch(const char *settings = "{\"silent\":true,\"keep_listening\":true}", bool has_radio = true)
        : node({ has_radio, hold, heap, [](const AppMemory &memory) { return s_watch->parts(memory); }, notice, wait, mesh_test_clock })
    {
        s_watch = this;
        mesh.settings_file.text = settings;
    }
    ~Watch()
    {
        node.give_way();
        s_watch = nullptr;
    }

    MeshParts parts(const AppMemory &memory)
    {
        MeshParts parts = mesh.parts();
        return { parts.radio, parts.settings_file, parts.history_file, parts.kept, parts.now, parts.time_of_day, parts.random, parts.mac,
                 memory, nullptr };
    }

    static void wait(uint32_t ms) { s_mesh_test_ms += ms; }

    void run(uint32_t ms)
    {
        for (uint32_t done = 0; done < ms; done += MeshSession::TICK_MS) {
            wait(MeshSession::TICK_MS);
            node.poll();
        }
    }
    /* What the board does while it sleeps: every 10 minutes it asks. */
    void sleep(uint32_t minutes)
    {
        for (uint32_t slept = 0; slept < minutes; slept += 10) {
            wait(10 * 60 * 1000);
            if (node.is_needed_asleep()) EXPECT_TRUE(node.sleeps_on());
        }
    }
    void ignore_anna()
    {
        const auto session = mesh.open();
        mesh.radio.hear(packet_of(ANNA, 500, { TEXT, "Spam", false, 0 }));
        mesh::run(*session, 100);
        session->ignore(ANNA);
    }
    void hear(uint32_t id, const char *text) { mesh.radio.hear(packet_of(ANNA, id, { TEXT, text, false, 0 })); }

    FakeMesh mesh;
    FakeHeap heap;
    OneOwnerPart radio{ "LoRa radio" };
    PartHold hold{ radio, "Mesh", [] { s_watch->node.give_way(); } }, other{ radio, "somebody else", [] {} };
    resource_error_t error = {};
    std::string shown;
    bool has_room = true;
    NewTextNotice notice{ { [] { return s_watch->has_room; },
                            [](const char *title, const char *text) { s_watch->shown += std::string(title) + "|" + text + "\n"; return true; },
                            mesh_test_clock } };
    BackgroundMesh node;
};

constexpr uint32_t A_MOMENT_MS = BackgroundMesh::RESUMES_AFTER_MS + 1000;

}   // namespace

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
        EXPECT_FALSE(watch.node.is_listening() || watch.hold.is_held() || watch.mesh.radio.is_on || watch.node.is_about_to_listen());
        EXPECT_FALSE(watch.node.is_needed_asleep());
        watch.other.take(&watch.error);
        watch.run(1000);
        EXPECT_FALSE(watch.node.is_waiting_for_radio() || watch.node.is_about_to_listen());
    }
    Watch without_radio("{\"keep_listening\":true}", false);
    EXPECT_FALSE(without_radio.node.is_about_to_listen());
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
    EXPECT_TRUE(watch.node.is_waiting_for_radio() && watch.node.is_about_to_listen());
    watch.other.give_back();
    watch.run(1000);
    EXPECT_FALSE(watch.node.is_listening());            /* another app may be about to open */
    EXPECT_TRUE(watch.node.is_about_to_listen());
    watch.run(A_MOMENT_MS);
    EXPECT_TRUE(watch.node.is_listening());
    EXPECT_FALSE(watch.node.is_about_to_listen());
}

TEST(mesh_waits_for_whoever_has_the_radio_from_the_start)
{
    Watch watch;
    EXPECT_TRUE(watch.node.is_about_to_listen());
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

TEST(mesh_does_what_was_chosen_in_the_app_when_that_has_closed)
{
    Watch watch;
    watch.run(A_MOMENT_MS);
    for (const bool is_wanted : { false, true }) {
        watch.other.take(&watch.error);
        watch.run(1000);
        watch.mesh.settings_file.text = is_wanted ? "{\"keep_listening\":true}" : "{\"keep_listening\":false}";
        watch.other.give_back();
        watch.run(A_MOMENT_MS);
        EXPECT_EQ(watch.node.is_listening(), is_wanted);
    }
}

TEST(mesh_shows_the_app_what_was_heard_without_it)
{
    Watch watch;
    watch.run(A_MOMENT_MS);
    watch.hear(1, "Hello");
    watch.run(1000);
    watch.other.take(&watch.error);
    const auto session = watch.mesh.open();
    EXPECT_EQ(session->messages().count(), 1u);
    EXPECT_EQ(session->new_messages(PUBLIC_CHANNEL), 1u);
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
    watch.run(BackgroundMesh::TRY_AGAIN_MS);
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
    watch.run(BackgroundMesh::TRY_AGAIN_MS + A_MOMENT_MS);
    EXPECT_FALSE(watch.node.is_listening() || watch.hold.is_held());
    watch.heap.large_blocks = SIZE_MAX;
    watch.run(BackgroundMesh::TRY_AGAIN_MS + A_MOMENT_MS);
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
    EXPECT_TRUE(s_mesh_test_ms - began_at_ms <= BackgroundMesh::LONGEST_WORK_ASLEEP_MS + 1000);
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

TEST(mesh_app_tells_that_the_history_was_lost_without_it)
{
    Watch watch;
    watch.mesh.history_file.is_damaged = true;
    watch.run(A_MOMENT_MS);
    EXPECT_TRUE(watch.node.is_listening());
    watch.other.take(&watch.error);
    auto session = watch.mesh.open();
    EXPECT_TRUE(session->has_lost_history());
    session->lost_history_was_told();
    EXPECT_FALSE(session->has_lost_history());
    session.reset();
    EXPECT_FALSE(watch.mesh.open()->has_lost_history());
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
        watch.run(BackgroundMesh::TRY_AGAIN_MS + A_MOMENT_MS);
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
    watch.run(BackgroundMesh::TRY_AGAIN_MS + A_MOMENT_MS);
    EXPECT_TRUE(watch.node.is_listening());
}
#endif
