#if defined(LIFECYCLE_HOST_TEST)
#include "phone_side.h"

using namespace mesh_phone;

TEST(news_phone_gets_the_messages_of_before)
{
    PhoneAndNode both;
    both.hear(ANNA, 5, "One");
    both.hear(ANNA, 6, "Two");
    const auto said = both.greet();
    EXPECT_EQ(said.size(), size_t{ 2 });
    EXPECT_TRUE(at(said, 0).payload() == "One" && at(said, 1).payload() == "Two");
}

TEST(news_node_comes_before_its_message)
{
    PhoneAndNode both;
    both.greet();
    both.hear(ANNA, 5, "Hi");
    const auto said = both.read();
    EXPECT_EQ(said.size(), size_t{ 2 });
    EXPECT_EQ(number_in(at(said, 0).part(Kind::NodeInfo), 1), ANNA);
    EXPECT_TRUE(at(said, 1).payload() == "Hi");
    EXPECT_TRUE(both.read().empty());
}

TEST(news_come_again_after_a_new_connection)
{
    PhoneAndNode both;
    both.hear(ANNA, 5, "One");
    both.greet();
    both.connect();
    EXPECT_EQ(both.greet().size(), size_t{ 1 });
}

TEST(news_leave_out_who_is_ignored)
{
    PhoneAndNode both;
    both.hear(ANNA, 5, "Spam");
    both.hear(BEN, 6, "Hi");
    both.node->ignore(ANNA);
    both.connect();
    const auto said = both.greet();
    EXPECT_EQ(said.size(), size_t{ 1 });
    EXPECT_TRUE(at(said, 0).payload() == "Hi");
}

TEST(news_tell_who_is_ignored_on_the_watch)
{
    PhoneAndNode both;
    both.hear(ANNA, 5, "Hi");
    both.greet();
    both.node->ignore(ANNA);
    const auto said = both.read();
    EXPECT_EQ(said.size(), size_t{ 1 });
    EXPECT_EQ(number_in(at(said, 0).part(Kind::NodeInfo), 11), 1u);
}

TEST(news_tell_a_new_name_of_the_watch)
{
    PhoneAndNode both;
    both.greet();
    both.node->rename("Piano", "PIA");
    const auto said = both.read();
    EXPECT_EQ(said.size(), size_t{ 1 });
    EXPECT_TRUE(bytes_in(bytes_in(at(said, 0).part(Kind::NodeInfo), 2), 2) == "Piano");
}

TEST(news_text_written_on_the_watch_is_told_with_its_fate)
{
    PhoneAndNode both;
    both.greet();
    both.node->send_text_as(500, 0, "From the watch");
    auto said = both.read();
    EXPECT_EQ(said.size(), size_t{ 1 });
    EXPECT_EQ(number_in(at(said, 0).part(Kind::Packet), 1), both.node->number());
    both.run(20000);
    EXPECT_TRUE(both.read().empty());
    both.another_node_repeats(500);
    said = both.read();
    EXPECT_EQ(said.size(), size_t{ 1 });
    EXPECT_TRUE(at(said, 0).is_outcome(500, RoutingError::None));
}

TEST(news_of_more_messages_than_the_watch_keeps_begin_with_the_oldest_left)
{
    PhoneAndNode both;
    both.greet();
    for (uint32_t i = 0; i < mesh::Conversation::MOST + 3; i++) both.hear(ANNA, 100 + i, std::to_string(i).c_str());
    const auto said = both.read();
    EXPECT_EQ(said.size(), mesh::Conversation::MOST + 1);
    EXPECT_TRUE(at(said, 1).payload() == "3");
}

/* Nobody knows whether the phone has it. */
TEST(news_text_of_the_watch_comes_again_after_a_new_connection)
{
    PhoneAndNode both;
    both.greet();
    both.node->send_text_as(500, 0, "From the watch");
    uint8_t lost[LONGEST_MESSAGE];
    both.session->next(lost);
    both.connect();
    const auto said = both.greet();
    EXPECT_TRUE(said.size() == 1 && at(said, 0).payload() == "From the watch");
    both.run(20000);
    both.another_node_repeats(500);
    EXPECT_TRUE(both.read().back().is_outcome(500, RoutingError::None));
}

TEST(news_outcome_that_was_lost_comes_again_after_a_new_connection)
{
    PhoneAndNode both;
    both.greet();
    both.write(text_to_all(500, "From the phone"));
    both.read();
    both.run(20000);
    both.another_node_repeats(500);
    EXPECT_TRUE(both.read().back().is_outcome(500, RoutingError::None));
    both.connect();
    EXPECT_TRUE(both.greet().back().is_outcome(500, RoutingError::None));
}

TEST(news_outcome_is_told_however_many_texts_wait)
{
    PhoneAndNode both;
    both.write_on_the_watch(900, 12);
    both.write(text_to_all(500, "From the phone"));
    both.read();
    both.run(20000);
    both.another_node_repeats(500);
    both.connect();
    EXPECT_TRUE(both.greet().back().is_outcome(500, RoutingError::None));
}

TEST(news_tell_what_a_node_said_when_it_is_listened_to_again)
{
    PhoneAndNode both;
    both.hear(ANNA, 5, "Before");
    both.node->ignore(ANNA);
    both.connect();
    EXPECT_TRUE(both.greet().empty());
    both.node->listen_to(ANNA);
    EXPECT_TRUE(both.read().back().payload() == "Before");
}

TEST(news_of_who_is_ignored_survive_a_question_for_the_settings)
{
    PhoneAndNode both;
    both.hear(ANNA, 5, "Hi");
    both.hear(BEN, 6, "Hi");
    both.greet();
    both.node->ignore(BEN);
    uint8_t bytes[LONGEST_MESSAGE];
    both.session->next(bytes);              /* Anna, and then Ben is left */
    both.write(wants(ONLY_SETTINGS));
    bool is_told = false;
    for (const Said &said : both.read()) {
        const std::string node = said.part(Kind::NodeInfo);
        is_told |= number_in(node, 1) == BEN && number_in(node, 11) == 1;
    }
    EXPECT_TRUE(is_told);
}

TEST(news_do_not_tell_nodes_twice_after_a_question_for_the_settings)
{
    PhoneAndNode both;
    both.greet();
    both.hear(ANNA, 5, "Hi");
    both.read();
    both.write(wants(ONLY_SETTINGS));
    EXPECT_TRUE(both.read().back().is(Kind::EverythingSaid));
}

#endif
