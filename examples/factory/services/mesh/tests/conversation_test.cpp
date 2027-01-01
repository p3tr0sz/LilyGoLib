#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  conversation_test.cpp
 * @brief The messages and what became of them.
 */
#include "services/mesh/conversation.h"

#include "tools/host_test.h"

#include <string>
#include <vector>

using namespace mesh;

static Message own_message(uint32_t id, Delivery delivery = Delivery::Waiting)
{
    return Conversation::message(PUBLIC_CHANNEL, 1, id, 0, delivery, "x");
}

TEST(mesh_conversation_keeps_the_newest)
{
    std::vector<Message> places(Conversation::MOST);
    Conversation messages(places.data());
    for (uint32_t id = 0; id < Conversation::MOST + 5; id++) messages.add(own_message(id));
    EXPECT_EQ(messages.count(), Conversation::MOST);
    EXPECT_EQ(messages.newest(0).id, Conversation::MOST + 4);
    EXPECT_EQ(messages.newest(Conversation::MOST - 1).id, 5u);
    EXPECT_FALSE(messages.delivered(1, 4, Delivery::Sent));
}

TEST(mesh_conversation_makes_the_text_safe)
{
    std::vector<Message> places(Conversation::MOST);
    Conversation messages(places.data());
    messages.add(Conversation::message(PUBLIC_CHANNEL, 1, 1, 0, Delivery::Heard, "a\nb\xFF"));
    EXPECT_STREQ(messages.newest(0).text, "a b?");
    messages.add(Conversation::message(PUBLIC_CHANNEL, 1, 1, 0, Delivery::Heard, std::string(500, 'a')));
    EXPECT_EQ(std::string(messages.newest(0).text).size(), sizeof(Message::text) - 1);
}

static bool is_news(Delivery known, Delivery news)
{
    std::vector<Message> places(Conversation::MOST);
    Conversation messages(places.data());
    messages.add(own_message(7, known));
    const bool was_news = messages.delivered(1, 7, news);
    EXPECT_TRUE(messages.newest(0).delivery == (was_news ? news : known));
    return was_news;
}

TEST(mesh_delivery_only_changes_when_something_new_is_known)
{
    EXPECT_TRUE(is_news(Delivery::Waiting, Delivery::Sent));
    EXPECT_TRUE(is_news(Delivery::Waiting, Delivery::NotSent));
    EXPECT_TRUE(is_news(Delivery::Waiting, Delivery::PassedOn));
    EXPECT_TRUE(is_news(Delivery::Sent, Delivery::PassedOn));
    EXPECT_TRUE(is_news(Delivery::NotSent, Delivery::PassedOn));
    EXPECT_FALSE(is_news(Delivery::PassedOn, Delivery::Sent));
    EXPECT_FALSE(is_news(Delivery::PassedOn, Delivery::PassedOn));
    EXPECT_FALSE(is_news(Delivery::Heard, Delivery::PassedOn));
}

TEST(mesh_only_messages_of_others_are_new)
{
    for (const Delivery delivery : { Delivery::Heard, Delivery::HeardAlone }) EXPECT_TRUE(own_message(1, delivery).is_new);
    for (const Delivery delivery : { Delivery::Waiting, Delivery::Sent, Delivery::PassedOn, Delivery::NotSent }) {
        EXPECT_FALSE(own_message(1, delivery).is_new);
    }
}

TEST(mesh_reading_one_channel_leaves_the_others_new)
{
    std::vector<Message> places(Conversation::MOST);
    Conversation messages(places.data());
    EXPECT_FALSE(messages.mark_read(1));
    for (const ChannelNumber channel : { 0, 1, 1 }) messages.add(Conversation::message(channel, 2, channel, 0, Delivery::Heard, "x"));
    EXPECT_TRUE(messages.mark_read(1));
    EXPECT_FALSE(messages.mark_read(1));
    EXPECT_TRUE(!messages.newest(0).is_new && !messages.newest(1).is_new && messages.newest(2).is_new);
}

TEST(mesh_delivery_is_of_the_message_of_that_node)
{
    std::vector<Message> places(Conversation::MOST);
    Conversation messages(places.data());
    messages.add(own_message(7));
    EXPECT_FALSE(messages.delivered(2, 7, Delivery::Sent));
    EXPECT_FALSE(messages.delivered(1, 8, Delivery::Sent));
    EXPECT_TRUE(messages.find(1, 7) == &messages.newest(0));
    EXPECT_TRUE(messages.find(1, 8) == nullptr);
}

static Message numbered(uint32_t id) { return Conversation::message(PUBLIC_CHANNEL, 7, id, 0, Delivery::Sent, "x"); }

TEST(conversation_says_what_came_after_a_number)
{
    std::array<Message, Conversation::MOST> places = {};
    Conversation conversation(places.data());
    uint32_t number = 0;
    EXPECT_TRUE(conversation.first_after(number) == nullptr);
    conversation.add(numbered(1));
    conversation.add(numbered(2));
    EXPECT_EQ(conversation.first_after(number)->id, 1u);
    EXPECT_EQ(conversation.first_after(number)->id, 2u);
    EXPECT_TRUE(conversation.first_after(number) == nullptr);
    EXPECT_EQ(number, conversation.last_number());
}

TEST(conversation_leaves_out_what_fell_out_meanwhile)
{
    std::array<Message, Conversation::MOST> places = {};
    Conversation conversation(places.data());
    for (uint32_t id = 1; id <= Conversation::MOST + 2; id++) conversation.add(numbered(id));
    uint32_t number = 1;
    EXPECT_EQ(conversation.first_after(number)->id, 3u);
    EXPECT_EQ(conversation.first_after(number)->id, 4u);
}

TEST(conversation_message_can_wait_again)
{
    std::array<Message, Conversation::MOST> places = {};
    Conversation conversation(places.data());
    conversation.add(numbered(1));
    EXPECT_TRUE(conversation.waits_again(7, 1));
    EXPECT_TRUE(conversation.find(7, 1)->delivery == Delivery::Waiting);
    EXPECT_FALSE(conversation.waits_again(7, 2));
}

#endif
