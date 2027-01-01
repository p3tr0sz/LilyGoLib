#if defined(LIFECYCLE_HOST_TEST)
#include "phone_side.h"

using namespace mesh_phone;

TEST(phone_heartbeat_is_answered_at_once)
{
    PhoneAndNode both;
    both.write(HEARTBEAT);
    const auto said = both.read();
    EXPECT_TRUE(said.size() == 1 && said[0].is(Kind::QueueStatus));
}

TEST(phone_heartbeat_is_answered_in_the_midst_of_everything)
{
    PhoneAndNode both;
    uint8_t bytes[LONGEST_MESSAGE];
    both.write(wants(ONLY_SETTINGS));
    both.session->next(bytes);
    both.write(HEARTBEAT);
    EXPECT_TRUE(Said(text_of(bytes, both.session->next(bytes))).is(Kind::QueueStatus));
    EXPECT_TRUE(Said(text_of(bytes, both.session->next(bytes))).is(Kind::NodeInfo));
}

TEST(phone_hears_nothing_before_it_asks)
{
    PhoneAndNode both;
    both.hear(ANNA, 5, "Hi");
    EXPECT_TRUE(both.read().empty());
}

TEST(phone_that_wants_only_settings_gets_news_a_while_later)
{
    PhoneAndNode both;
    both.hear(ANNA, 5, "Hi");
    both.write(wants(ONLY_SETTINGS));
    EXPECT_TRUE(both.read().back().is(Kind::EverythingSaid));
    both.run(PhoneSession::WAITS_FOR_NODES_MS);
    EXPECT_EQ(both.read().size(), size_t{ 2 });
}

TEST(phone_text_goes_on_air_and_is_not_told_back)
{
    PhoneAndNode both;
    both.greet();
    both.write(text_to_all(500, "From the phone"));
    const auto said = both.read();
    EXPECT_TRUE(said.size() == 1 && number_in(said[0].part(Kind::QueueStatus), 1) == 0);
    both.run(20000);
    std::vector<uint8_t> bytes = both.sent(500);
    const auto sent = mesh::opened(bytes);
    EXPECT_TRUE(sent && sent->data.payload == "From the phone");
}

TEST(phone_hears_what_became_of_its_text_after_a_new_connection)
{
    PhoneAndNode both;
    both.greet();
    both.write(text_to_all(500, "From the phone"));
    both.read();
    both.run(20000);
    both.another_node_repeats(500);
    both.connect();
    const auto said = both.greet();
    EXPECT_TRUE(!said.empty() && said.back().is_outcome(500, RoutingError::None));
}

TEST(phone_text_that_was_not_sent_can_be_repeated_with_its_number)
{
    PhoneAndNode both;
    both.greet();
    both.write(text_to_all(500, "Again"));
    both.mesh.radio.events.push_back(LoraEvent::Broken);
    both.run(100);
    EXPECT_TRUE(both.read().back().is_outcome(500, RoutingError::NoRadio));
    both.write(text_to_all(500, "Again"));
    EXPECT_TRUE(both.read().back().is_outcome(500, RoutingError::NoRadio));
    both.node->start_radio();
    both.write(text_to_all(500, "Again"));
    EXPECT_EQ(both.read().size(), size_t{ 1 });
    both.run(20000);
    EXPECT_FALSE(both.sent(500).empty());
    EXPECT_EQ(both.node->messages().count(), size_t{ 1 });
}

TEST(phone_text_that_still_waits_is_not_sent_twice)
{
    PhoneAndNode both;
    both.write(text_to_all(500, "Once"));
    both.write(text_to_all(500, "Once"));
    both.run(60000);
    size_t times = 0;
    for (auto bytes : both.mesh.radio.sent) times += mesh::opened(bytes)->header.id == 500;
    EXPECT_EQ(times, size_t{ 1 });
}

TEST(phone_refuses_what_the_watch_does_not_send)
{
    PhoneAndNode both;
    const auto error = [&](const std::string &message) {
        both.write(message);
        return static_cast<RoutingError>(number_in(both.read().back().payload(), 3));
    };
    EXPECT_TRUE(error(packet_to(ANNA, 500, { TEXT, "Private", false, 0 })) == RoutingError::NotAllowed);
    EXPECT_TRUE(error(packet_to(mesh::EVERYBODY, 501, { TEXT, "+1", false, 1 })) == RoutingError::NotAllowed);
    EXPECT_TRUE(error(packet_to(mesh::EVERYBODY, 502, { 3, "position", false, 0 })) == RoutingError::NotAllowed);
    EXPECT_TRUE(error(packet_to(mesh::EVERYBODY, 503, { TEXT, "Hi", false, 0 }, 1)) == RoutingError::NoSuchChannel);
    EXPECT_TRUE(error(text_to_all(504, std::string(mesh::LONGEST_TEXT + 1, 'x').c_str())) == RoutingError::TooLong);
    EXPECT_TRUE(error(text_to_all(505, "  ")) == RoutingError::MakesNoSense);
    EXPECT_TRUE(error(packet_to(ANNA, 506, { ADMIN_PORT, number_field(97, 1), false, 0 })) == RoutingError::NotAllowed);
    EXPECT_EQ(both.node->messages().count(), size_t{ 0 });
}

TEST(phone_that_writes_too_much_is_told_so)
{
    PhoneAndNode both;
    std::vector<Said> said;
    for (uint32_t id = 500; id < 500 + mesh::Transmitter::MOST + 1; id++) {
        both.write(text_to_all(id, "Flood"));
        said = both.read();
    }
    EXPECT_TRUE(said.back().is_outcome(500 + mesh::Transmitter::MOST, RoutingError::TooMany));
}

TEST(phone_that_does_not_read_has_to_wait)
{
    PhoneAndNode both;
    int taken = 0;
    for (; both.session->can_take() && taken < 100; taken++) both.session->take(HEARTBEAT);
    EXPECT_TRUE(taken < 100);
    both.read();
    EXPECT_TRUE(both.session->can_take());
}

/* Sound messages with a few bytes changed come further than noise does. */
TEST(phone_damaged_messages_do_no_harm)
{
    PhoneAndNode both;
    both.hear(ANNA, 5, "Hi");
    const std::string sound[] = { text_to_all(500, "Hello"), wants(7), HEARTBEAT,
                                  packet_to(both.node->number(), 77, { ADMIN_PORT, bytes_field(32, bytes_field(2, "Name")), false, 0 }),
                                  packet_to(both.node->number(), 78, { ADMIN_PORT, number_field(47, ANNA), false, 0 }),
                                  packet_to(both.node->number(), 79, { ADMIN_PORT, bytes_field(34, bytes_field(6, number_field(7, 1))), false, 0 }) };
    uint32_t random = 1;
    const auto any = [&](size_t below) { return ((random = random * 1664525u + 1013904223u) >> 8) % below; };
    for (int i = 0; i < 20000; i++) {
        std::string message = sound[any(std::size(sound))];
        for (size_t changes = any(4); changes > 0; changes--) message[any(message.size())] = static_cast<char>(any(256));
        if (any(8) == 0) message.resize(any(message.size()));
        both.session->take(message);
        if (!both.session->can_take()) both.read();
        if (both.session->has_ended()) both.connect();
    }
    EXPECT_TRUE(both.node->messages().count() <= mesh::Conversation::MOST);
    EXPECT_TRUE(both.node->plan().modem.spreading_factor == mesh::long_fast_in_europe().modem.spreading_factor);
}

TEST(phone_text_with_the_number_of_another_one_is_refused)
{
    PhoneAndNode both;
    both.greet();
    both.write(text_to_all(500, "One"));
    both.read();
    both.write(text_to_all(500, "Two"));
    EXPECT_TRUE(both.read().back().is_outcome(500, RoutingError::MakesNoSense));
    EXPECT_TRUE(std::string(both.node->messages().newest(0).text) == "One");
}

TEST(phone_repeated_text_goes_on_air_as_it_was)
{
    PhoneAndNode both;
    both.greet();
    both.write(text_to_all(500, "One\nTwo"));
    both.run(20000);
    both.mesh.radio.sent.clear();
    both.write(text_to_all(500, "One\nTwo"));
    both.run(20000);
    std::vector<uint8_t> bytes = both.sent(500);
    const auto sent = mesh::opened(bytes);
    EXPECT_TRUE(sent && sent->data.payload == "One\nTwo");
}

static size_t outcomes_of(uint32_t id, const std::vector<Said> &said)
{
    size_t count = 0;
    for (const Said &one : said) count += one.port() == ROUTING && one.answers() == id;
    return count;
}

TEST(phone_text_repeated_before_its_outcome_was_read_has_one_outcome)
{
    PhoneAndNode both;
    both.greet();
    both.write(text_to_all(500, "Hi"));
    both.read();
    both.run(20000);
    both.another_node_repeats(500);
    both.write(text_to_all(500, "Hi"));
    EXPECT_EQ(outcomes_of(500, both.read()), size_t{ 1 });
}

TEST(phone_repeated_text_that_is_refused_has_one_outcome)
{
    PhoneAndNode both;
    both.greet();
    both.write(text_to_all(500, "Hi"));
    both.read();
    both.mesh.radio.events.push_back(LoraEvent::Broken);
    both.run(100);
    both.node->start_radio();
    for (uint32_t i = 0; i < mesh::Transmitter::MOST; i++) both.node->send_text_as(600 + i, 0, "Before it");
    both.write(text_to_all(500, "Hi"));
    const auto said = both.read();
    EXPECT_EQ(outcomes_of(500, said), size_t{ 1 });
}

TEST(phone_says_goodbye)
{
    PhoneAndNode both;
    EXPECT_FALSE(both.session->has_ended());
    both.write(GOODBYE);
    EXPECT_TRUE(both.session->has_ended());
}

TEST(phone_text_repeated_right_after_a_new_connection_has_one_outcome)
{
    PhoneAndNode both;
    both.greet();
    both.write(text_to_all(500, "Hi"));
    both.read();
    both.run(20000);
    both.another_node_repeats(500);
    both.connect();
    both.write(text_to_all(500, "Hi"));
    size_t outcomes = outcomes_of(500, both.read());
    outcomes += outcomes_of(500, both.greet());
    EXPECT_EQ(outcomes, size_t{ 1 });
}

TEST(phone_text_keeps_its_outcome_when_another_one_with_its_number_is_refused)
{
    PhoneAndNode both;
    both.greet();
    both.write(text_to_all(500, "One"));
    both.read();
    both.run(20000);
    both.another_node_repeats(500);
    both.write(text_to_all(500, "Two"));
    EXPECT_TRUE(both.read().back().is_outcome(500, RoutingError::None));
}

TEST(phone_text_that_fails_twice_is_told_twice)
{
    PhoneAndNode both;
    both.greet();
    for (int i = 0; i < 2; i++) {
        both.node->start_radio();
        both.write(text_to_all(500, "Hi"));
        both.mesh.radio.events.push_back(LoraEvent::Broken);
        both.run(100);
        EXPECT_TRUE(both.read().back().is_outcome(500, RoutingError::NoRadio));
    }
}

/* Long texts fill the hour; the next one waits until nobody expects it any more. */
TEST(phone_is_told_that_the_hour_is_used)
{
    PhoneAndNode both;
    both.greet();
    const std::string text(mesh::LONGEST_TEXT, 'x');
    bool is_told = false;
    for (uint32_t id = 500; id < 1500 && !is_told; id++) {
        both.write(text_to_all(id, text.c_str()));
        both.run(5000);
        if (both.node->radio_state() == mesh::RadioState::HasUsedItsTime) both.run(mesh::Transmitter::LONGEST_WAIT_MS);
        for (const Said &said : both.read()) is_told |= said.is_outcome(id, RoutingError::HasUsedItsTime);
    }
    EXPECT_TRUE(is_told);
}

#endif
