#if defined(LIFECYCLE_HOST_TEST)
#include "phone_side.h"

using namespace mesh_phone;

TEST(awaited_text_has_no_fate_while_nobody_knows)
{
    PhoneAndNode both;
    AwaitedTexts awaited(*both.node);
    both.node->send_text_as(500, 0, "Hi");
    awaited.add(500);
    EXPECT_FALSE(awaited.next_outcome());
    both.run(20000);
    EXPECT_TRUE(both.node->messages().find(both.node->number(), 500)->delivery == mesh::Delivery::Sent);
    EXPECT_FALSE(awaited.next_outcome());
    EXPECT_TRUE(awaited.has(500));
}

TEST(awaited_text_arrived_when_another_node_repeats_it)
{
    PhoneAndNode both;
    AwaitedTexts awaited(*both.node);
    both.node->send_text_as(500, 0, "Hi");
    awaited.add(500);
    both.run(20000);
    both.another_node_repeats(500);
    const auto outcome = awaited.next_outcome();
    EXPECT_TRUE(outcome && outcome->id == 500 && outcome->error == RoutingError::None);
    EXPECT_FALSE(awaited.next_outcome());
}

TEST(awaited_text_fails_when_the_radio_breaks)
{
    PhoneAndNode both;
    AwaitedTexts awaited(*both.node);
    both.node->send_text_as(500, 0, "Hi");
    awaited.add(500);
    both.mesh.radio.events.push_back(LoraEvent::Broken);
    both.run(100);
    const auto outcome = awaited.next_outcome();
    EXPECT_TRUE(outcome && outcome->error == RoutingError::NoRadio);
}

/* The reason is that of the moment, also when the radio works again before the phone reads it. */
TEST(awaited_text_keeps_the_reason_why_it_was_not_sent)
{
    PhoneAndNode both;
    AwaitedTexts awaited(*both.node);
    both.node->send_text_as(500, 0, "Hi");
    awaited.add(500);
    both.mesh.radio.events.push_back(LoraEvent::Broken);
    both.run(100);
    both.node->start_radio();
    const auto outcome = awaited.next_outcome();
    EXPECT_TRUE(outcome && outcome->error == RoutingError::NoRadio);
}

TEST(awaited_text_whose_fate_was_answered_is_not_told_again)
{
    PhoneAndNode both;
    AwaitedTexts awaited(*both.node);
    both.node->send_text_as(500, 0, "Hi");
    awaited.add(500);
    both.run(20000);
    both.another_node_repeats(500);
    awaited.was_answered(500);
    EXPECT_FALSE(awaited.next_outcome());
}

TEST(awaited_texts_have_a_place_for_each_that_is_left)
{
    PhoneAndNode both;
    AwaitedTexts awaited(*both.node);
    const uint32_t count = mesh::Conversation::MOST + 5;
    for (uint32_t id = 1; id <= count; id++) {
        both.node->send_text_as(id, 0, "Hi");
        awaited.add(id);
        both.run(20000);
    }
    EXPECT_FALSE(awaited.has(0));
    for (uint32_t id = 6; id <= count; id++) EXPECT_TRUE(awaited.has(id));
}

#endif
