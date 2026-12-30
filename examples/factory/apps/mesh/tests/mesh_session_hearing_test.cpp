#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  mesh_session_hearing_test.cpp
 * @brief What the watch makes of the packets of others.
 */
#include "apps/mesh/domain/node_info.h"
#include "fake_mesh.h"
#include "tools/host_test.h"

using namespace mesh;

static constexpr uint32_t TEXT = 1, NODE_INFO = 4, TELEMETRY = 67;
static constexpr NodeNumber ANNA = 0xa1b2c3d4;

namespace {

/* Has said its name already, so what comes after it is an answer. */
struct Listener {
    Listener() : session(mesh.open())
    {
        run(*session, 10000);
        mesh.radio.sent.clear();
    }

    void hear(const std::vector<uint8_t> &bytes)
    {
        mesh.radio.hear(bytes);
        run(*session, 2000);
    }

    void hear_names(uint32_t id, bool wants_response, NodeNumber to = EVERYBODY)
    {
        uint8_t info[100];
        const size_t size = write_own_node_info(ANNA, names_from("Anna", "AN", 1), info, sizeof(info));
        hear(packet_of(ANNA, id, { NODE_INFO, { reinterpret_cast<char *>(info), size }, wants_response, 0 }, to));
    }

    FakeMesh mesh;
    std::unique_ptr<MeshSession> session;
};

}   // namespace

TEST(mesh_text_of_another_node_is_shown_once)
{
    Listener listener;
    const auto packet = packet_of(ANNA, 1, { TEXT, "Hello", false, 0 });
    listener.hear(packet);
    listener.hear(packet);
    EXPECT_EQ(listener.session->messages().count(), 1u);
    EXPECT_STREQ(listener.session->messages().newest(0).text, "Hello");
    const Node *const node = listener.session->nodes().find(ANNA);
    EXPECT_TRUE(node && node->rssi_dbm == -90 && node->snr_db == 6 && node->hops == 1 && node->heard_at == 1767139200);
}

TEST(mesh_copy_of_a_text_is_no_new_one_however_late_it_comes)
{
    Listener listener;
    const auto packet = packet_of(ANNA, 1, { TEXT, "Hello", false, 0 });
    listener.hear(packet);
    for (uint32_t id = 2; id < 2 + SeenPackets::MOST; id++) listener.hear(packet_of(ANNA, id, { TELEMETRY, "x", false, 0 }));
    listener.hear(packet);
    EXPECT_EQ(listener.session->messages().count(), 1u);
    listener.session.reset();
    listener.session = listener.mesh.open();
    listener.hear(packet);
    EXPECT_EQ(listener.session->messages().count(), 1u);
}

TEST(mesh_text_to_this_watch_alone_is_told_from_one_to_everybody)
{
    Listener listener;
    listener.hear(packet_of(ANNA, 1, { TEXT, "Psst", false, 0 }, listener.session->number()));
    EXPECT_TRUE(listener.session->messages().newest(0).delivery == Delivery::HeardAlone);
}

/* Each stranger is a node without a name. The hour belongs to the person who types. */
TEST(mesh_crowd_of_strangers_does_not_use_up_the_hour)
{
    Listener listener;
    size_t typed = 0;
    for (uint32_t second = 0; second < 3600; second += 2) {
        listener.hear(packet_of(1000 + second, 1, { TEXT, "Who are you?", false, 0 }));
        if (second % 60 == 0 && listener.session->send_text("Hello") == SendResult::Queued) typed++;
    }
    EXPECT_EQ(typed, 60u);
    EXPECT_TRUE(listener.mesh.radio.sent.size() <= typed + 3600 * 1000 / MeshSession::ASKS_EVERY_MS + 1);
}

TEST(mesh_node_without_a_name_is_asked_for_it_now_and_then)
{
    Listener listener;
    listener.hear(packet_of(ANNA, 1, { TEXT, "Hello", false, 0 }));
    listener.hear(packet_of(ANNA, 2, { TEXT, "Hello?", false, 0 }));
    EXPECT_EQ(listener.mesh.radio.sent.size(), 1u);
    run(*listener.session, MeshSession::ASKS_EVERY_MS);
    listener.hear(packet_of(ANNA, 3, { TEXT, "Hello!", false, 0 }));
    EXPECT_EQ(listener.mesh.radio.sent.size(), 1u);
    listener.hear(packet_of(ANNA + 1, 4, { TEXT, "Hi", false, 0 }));
    EXPECT_EQ(listener.mesh.radio.sent.size(), 2u);             /* that is somebody else */
    run(*listener.session, MeshSession::SAME_NODE_AGAIN_MS);
    listener.hear(packet_of(ANNA, 5, { TEXT, "Hello?!", false, 0 }));
    EXPECT_EQ(listener.mesh.radio.sent.size(), 3u);
    const auto packet = opened(listener.mesh.radio.sent[0]);
    EXPECT_TRUE(packet && packet->header.to == ANNA && packet->data.port == NODE_INFO && packet->data.wants_response);
}

TEST(mesh_names_of_another_node_are_kept)
{
    Listener listener;
    listener.hear_names(1, false);
    const Node *const node = listener.session->nodes().find(ANNA);
    EXPECT_TRUE(node && node->has_said_names && node->names == names_from("Anna", "AN", 1));
    EXPECT_TRUE(listener.mesh.radio.sent.empty());
}

TEST(mesh_question_for_the_name_is_answered_every_ten_minutes_at_most)
{
    Listener listener;
    listener.hear_names(1, true);
    EXPECT_TRUE(listener.mesh.radio.sent.empty());              /* it was said seconds ago */
    run(*listener.session, MeshSession::NAME_NOT_AGAIN_MS);
    listener.hear_names(2, true, 12345);
    EXPECT_TRUE(listener.mesh.radio.sent.empty());              /* somebody else was asked */
    listener.hear_names(3, true, listener.session->number());
    listener.hear_names(4, true);
    EXPECT_EQ(listener.mesh.radio.sent.size(), 1u);
}

TEST(mesh_question_for_the_name_is_answered_after_what_waits)
{
    Listener listener;
    run(*listener.session, MeshSession::NAME_NOT_AGAIN_MS);
    listener.session->send_text("One");
    listener.session->send_text("Two");
    listener.hear_names(1, true);
    run(*listener.session, 5000);
    EXPECT_EQ(listener.mesh.radio.sent.size(), 3u);
    const auto packet = opened(listener.mesh.radio.sent.back());
    EXPECT_TRUE(packet && packet->data.port == NODE_INFO && packet->header.to == EVERYBODY);
    run(*listener.session, 60000);
    EXPECT_EQ(listener.mesh.radio.sent.size(), 3u);
}

TEST(mesh_other_packets_only_show_that_the_node_is_there)
{
    Listener listener;
    listener.hear(packet_of(ANNA, 1, { TELEMETRY, "xyz", false, 0 }));
    listener.hear(packet_of(ANNA, 2, { TEXT, "+", false, 1 }));
    listener.hear(packet_of(ANNA, 3, { TEXT, "", false, 0 }));
    listener.hear(packet_of(ANNA, 4, { TEXT, "for Ben", false, 0 }, 12345));
    auto of_another_channel = packet_of(ANNA + 1, 5, { TEXT, "secret", false, 0 });
    of_another_channel[13] ^= 1;
    listener.hear(of_another_channel);
    EXPECT_EQ(listener.session->messages().count(), 0u);
    EXPECT_EQ(listener.session->nodes().count(), 1u);       /* nobody knows whether that other one is real */
}

TEST(mesh_noise_is_passed_over)
{
    Listener listener;
    const uint32_t version = listener.session->nodes_version();
    listener.hear({ 1, 2, 3 });
    listener.hear(std::vector<uint8_t>(16, 0));
    EXPECT_EQ(listener.session->nodes_version(), version);
    listener.hear(packet_of(ANNA, 1, { TEXT, "Hello", false, 0 }));
    EXPECT_TRUE(listener.session->nodes_version() != version);
}
#endif
