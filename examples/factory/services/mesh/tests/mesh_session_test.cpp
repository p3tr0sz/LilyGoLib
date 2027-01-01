#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  mesh_session_test.cpp
 * @brief The watch as a node: what it sends, and when it holds back.
 */
#include "services/mesh/mesh_session.h"

#include "services/mesh/node_info.h"
#include "fake_mesh.h"
#include "tools/host_test.h"

using namespace mesh;

static constexpr uint32_t TEXT = 1, NODE_INFO = 4, HOUR_MS = 60 * 60 * 1000;

static uint32_t packet_of_own_name(FakeMesh &mesh) { return opened(mesh.radio.sent.front())->header.id; }

TEST(mesh_session_says_its_name_once_and_again_after_three_hours)
{
    FakeMesh mesh;
    auto session = mesh.open();
    run(*session, 10000);
    EXPECT_EQ(mesh.radio.sent.size(), 1u);
    const auto packet = opened(mesh.radio.sent[0]);
    EXPECT_TRUE(packet && packet->header.to == EVERYBODY && packet->header.from == session->number());
    EXPECT_TRUE(packet && packet->data.port == NODE_INFO && !packet->data.wants_response);
    EXPECT_TRUE(packet && packet->header.hop_limit == 3 && packet->header.hop_start == 3 && !packet->header.wants_ack);
    run(*session, 3 * HOUR_MS);
    EXPECT_EQ(mesh.radio.sent.size(), 2u);
}

TEST(mesh_session_does_not_say_its_name_each_time_it_is_opened)
{
    FakeMesh mesh;
    run(*mesh.open(), 10000);
    run(*mesh.open(), 10000);
    EXPECT_EQ(mesh.radio.sent.size(), 1u);
    EXPECT_FALSE(mesh.radio.is_on);
}

/* Closed before it was on air, then while it was. */
TEST(mesh_session_says_its_name_again_when_it_did_not_go_out)
{
    FakeMesh mesh;
    mesh.open()->tick();
    EXPECT_TRUE(mesh.radio.sent.empty());
    {
        auto session = mesh.open();
        mesh.radio.answers = false;
        run(*session, 1000);
        mesh.radio.events.push_back(LoraEvent::ChannelFree);
        run(*session, 50);
        EXPECT_EQ(mesh.radio.sent.size(), 1u);
    }
    mesh.radio.answers = true;
    auto session = mesh.open();
    run(*session, 10000);
    EXPECT_EQ(mesh.radio.sent.size(), 2u);
    run(*session, HOUR_MS);
    EXPECT_EQ(mesh.radio.sent.size(), 2u);
}

TEST(mesh_session_whose_name_was_lost_says_it_a_little_later)
{
    FakeMesh mesh;
    auto session = mesh.open();
    mesh.radio.answers = false;
    run(*session, 1000);
    mesh.radio.events.push_back(LoraEvent::ChannelFree);
    mesh.radio.events.push_back(LoraEvent::NotSent);
    mesh.radio.answers = true;
    run(*session, OwnName::PUT_OFF_MS - 1000);
    EXPECT_EQ(mesh.radio.sent.size(), 1u);
    run(*session, 3000);
    EXPECT_EQ(mesh.radio.sent.size(), 2u);
}

TEST(mesh_session_keeps_the_air_time_of_what_is_on_air_when_it_closes)
{
    FakeMesh mesh;
    {
        auto session = mesh.open();
        mesh.radio.answers = false;
        run(*session, 1000);
        EXPECT_EQ(mesh.radio.looks, 1);
        mesh.radio.events.push_back(LoraEvent::ChannelFree);
        run(*session, 50);
        EXPECT_TRUE(session->radio_state() == RadioState::OnAir);
    }
    EXPECT_TRUE(kept_radio_use(mesh.kept).duty_cycle.used_ms(s_mesh_test_ms) > 0);
}

TEST(mesh_session_starts_the_radio_as_the_plan_says)
{
    FakeMesh mesh;
    auto session = mesh.open();
    EXPECT_EQ(mesh.radio.settings.frequency_khz, 869525u);
    EXPECT_EQ(mesh.radio.settings.sync_word, 0x2B);
    EXPECT_EQ(mesh.radio.settings.preamble_symbols, 16);
    EXPECT_TRUE(session->radio_state() == RadioState::Listening && !session->has_problem());
}

TEST(mesh_session_without_a_radio_shows_the_history_and_sends_nothing)
{
    FakeMesh mesh;
    mesh.radio.can_start = false;
    mesh.history_file.text = "message\t0000000a\t00000001\t0\t0\tHello\n";
    auto session = mesh.open();
    run(*session, 1000);
    EXPECT_TRUE(session->radio_state() == RadioState::Refused);
    EXPECT_TRUE(session->send_text(PUBLIC_CHANNEL, "Hi") == SendResult::RadioIsOff);
    EXPECT_EQ(session->messages().count(), 1u);
    EXPECT_TRUE(session->rename("Anna", "AN"));
    EXPECT_TRUE(mesh.radio.sent.empty());
}

TEST(mesh_session_sends_a_text_and_notices_that_it_was_passed_on)
{
    FakeMesh mesh;
    auto session = mesh.open();
    run(*session, 10000);
    EXPECT_TRUE(session->send_text(PUBLIC_CHANNEL, "Hello") == SendResult::Queued);
    EXPECT_TRUE(session->messages().newest(0).delivery == Delivery::Waiting);
    run(*session, 1000);
    EXPECT_TRUE(session->messages().newest(0).delivery == Delivery::Sent);
    const std::vector<uint8_t> on_air = mesh.radio.sent.back();
    std::vector<uint8_t> copy = on_air;
    const auto packet = opened(copy);
    EXPECT_TRUE(packet && packet->data.port == TEXT && packet->data.payload == "Hello");
    mesh.radio.hear(on_air);
    run(*session, 50);
    EXPECT_TRUE(session->messages().newest(0).delivery == Delivery::PassedOn);
    EXPECT_EQ(session->messages().count(), 1u);
    EXPECT_EQ(session->nodes().count(), 0u);
}

TEST(mesh_session_says_why_it_does_not_send)
{
    FakeMesh mesh;
    auto session = mesh.open();
    EXPECT_TRUE(session->send_text(PUBLIC_CHANNEL, "") == SendResult::Empty);
    EXPECT_TRUE(session->send_text(PUBLIC_CHANNEL, "   ") == SendResult::Empty);
    EXPECT_TRUE(session->send_text(PUBLIC_CHANNEL, std::string(LONGEST_TEXT + 1, 'a')) == SendResult::TooLong);
    EXPECT_TRUE(session->send_text(PUBLIC_CHANNEL, std::string(LONGEST_TEXT, 'a')) == SendResult::Queued);
    for (size_t i = 1; i < Transmitter::MOST; i++) EXPECT_TRUE(session->send_text(PUBLIC_CHANNEL, "a") == SendResult::Queued);
    EXPECT_TRUE(session->send_text(PUBLIC_CHANNEL, "a") == SendResult::TooManyWaiting);
    EXPECT_EQ(session->messages().count(), Transmitter::MOST);
}

/* As a phone does it, which then waits for news of this number. */
TEST(mesh_session_sends_a_text_under_a_number_from_outside_once)
{
    FakeMesh mesh;
    auto session = mesh.open();
    run(*session, 10000);
    EXPECT_TRUE(session->send_text_as(0xCAFE, PUBLIC_CHANNEL, "Hello") == SendResult::Queued);
    EXPECT_TRUE(session->send_text_as(0xCAFE, PUBLIC_CHANNEL, "Hello") == SendResult::NumberIsUsed);
    run(*session, 2000);
    const auto packet = opened(mesh.radio.sent.back());
    EXPECT_TRUE(packet && packet->header.id == 0xCAFE && packet->data.payload == "Hello");
    EXPECT_TRUE(session->messages().find(session->number(), 0xCAFE)->delivery == Delivery::Sent);
    EXPECT_TRUE(session->send_text_as(0xCAFE, PUBLIC_CHANNEL, "Other") == SendResult::NumberIsUsed);
    EXPECT_TRUE(session->send_text_as(0, PUBLIC_CHANNEL, "Hello") == SendResult::NumberIsUsed);
    EXPECT_TRUE(session->send_text_as(packet_of_own_name(mesh), PUBLIC_CHANNEL, "Hello") == SendResult::NumberIsUsed);
    session.reset();
    session = mesh.open();
    EXPECT_TRUE(session->send_text_as(0xCAFE, PUBLIC_CHANNEL, "Hello") == SendResult::NumberIsUsed);
    EXPECT_EQ(session->messages().count(), 1u);
}

TEST(mesh_session_takes_a_number_again_that_was_not_sent)
{
    FakeMesh mesh;
    auto session = mesh.open();
    EXPECT_TRUE(session->send_text_as(1, PUBLIC_CHANNEL, "") == SendResult::Empty);
    EXPECT_TRUE(session->send_text_as(1, PUBLIC_CHANNEL, std::string(LONGEST_TEXT + 1, 'a')) == SendResult::TooLong);
    for (size_t i = 0; i < Transmitter::MOST; i++) session->send_text(PUBLIC_CHANNEL, "a");
    EXPECT_TRUE(session->send_text_as(1, PUBLIC_CHANNEL, "Hello") == SendResult::TooManyWaiting);
    run(*session, 20000);
    EXPECT_TRUE(session->send_text_as(1, PUBLIC_CHANNEL, "Hello") == SendResult::Queued);
}

TEST(mesh_session_gives_up_what_waits_when_the_radio_breaks)
{
    FakeMesh mesh;
    auto session = mesh.open();
    session->send_text(PUBLIC_CHANNEL, "a");
    session->send_text(PUBLIC_CHANNEL, "b");
    mesh.radio.events.push_back(LoraEvent::Broken);
    run(*session, 50);
    EXPECT_TRUE(session->radio_state() == RadioState::Broken);
    EXPECT_TRUE(session->messages().newest(0).delivery == Delivery::NotSent);
    EXPECT_TRUE(session->messages().newest(1).delivery == Delivery::NotSent);
}

TEST(mesh_session_says_a_new_name_after_it_was_closed_too_soon)
{
    FakeMesh mesh;
    {
        auto session = mesh.open();
        run(*session, 10000);
        session->rename("Anna", "AN");
    }
    run(*mesh.open(), 1000);
    EXPECT_EQ(mesh.radio.sent.size(), 2u);
}

TEST(mesh_session_keeps_what_it_wrote_for_the_next_time)
{
    FakeMesh mesh;
    {
        auto session = mesh.open();
        session->rename("Anna", "AN");
        mesh.radio.hear(packet_of(10, 1, { TEXT, "Hello", false, 0 }));
        run(*session, 1000);
    }
    auto session = mesh.open();
    EXPECT_TRUE(session->names() == names_from("Anna", "AN", 1));
    EXPECT_TRUE(session->messages().count() == 1 && session->nodes().count() == 1);
}

TEST(mesh_session_with_new_names_says_them_once)
{
    FakeMesh mesh;
    auto session = mesh.open();
    run(*session, 10000);
    EXPECT_TRUE(session->rename("Anna", "XY"));
    run(*session, 3000);
    EXPECT_TRUE(session->rename("Anna", "AN"));
    run(*session, 10000);
    EXPECT_TRUE(session->rename("Anna", "AN"));
    run(*session, 10000);
    EXPECT_EQ(mesh.radio.sent.size(), 2u);
    const auto packet = opened(mesh.radio.sent.back());
    EXPECT_TRUE(packet && read_node_info(packet->data.payload, 1) == names_from("Anna", "AN", 1));
    mesh.settings_file.can_write = false;
    EXPECT_FALSE(session->rename("Ben", "BE"));
    mesh.settings_file.has_no_memory = true;
    EXPECT_FALSE(session->rename("Cleo", "CL"));
    EXPECT_STREQ(session->names().long_name, "Cleo");
}

/* It may have been on air each time. */
TEST(mesh_name_waits_longer_and_longer_when_the_radio_never_says_that_it_was_sent)
{
    FakeMesh mesh;
    mesh.radio.after_sending = LoraEvent::NotSent;
    auto session = mesh.open();
    run(*session, 60 * 60 * 1000);
    EXPECT_TRUE(mesh.radio.sent.size() > 5 && mesh.radio.sent.size() < 15);
    mesh.radio.after_sending = LoraEvent::Sent;
    run(*session, 60 * 60 * 1000);
    const size_t sent = mesh.radio.sent.size();
    run(*session, 60 * 60 * 1000);
    EXPECT_EQ(mesh.radio.sent.size(), sent);
}

TEST(mesh_text_that_was_not_sent_is_sent_again_with_its_number)
{
    FakeMesh mesh;
    const auto session = mesh.open();
    EXPECT_TRUE(session->send_again(500, "Again") == SendResult::NumberIsUsed);
    session->send_text_as(500, PUBLIC_CHANNEL, "Again");
    EXPECT_TRUE(session->send_again(500, "Again") == SendResult::NumberIsUsed);
    mesh.radio.events.push_back(LoraEvent::Broken);
    run(*session, 100);
    EXPECT_TRUE(session->send_again(500, "Again") == SendResult::RadioIsOff);
    session->start_radio();
    EXPECT_TRUE(session->send_again(500, "Another one") == SendResult::NumberIsUsed);
    EXPECT_TRUE(session->send_again(500, "Again") == SendResult::Queued);
    EXPECT_TRUE(session->messages().newest(0).delivery == Delivery::Waiting);
    run(*session, 60000);
    EXPECT_TRUE(session->messages().newest(0).delivery == Delivery::Sent);
    EXPECT_EQ(session->messages().count(), size_t{ 1 });
}

#endif
