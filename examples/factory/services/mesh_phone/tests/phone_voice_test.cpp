#if defined(LIFECYCLE_HOST_TEST)
#include "phone_side.h"

using namespace mesh_phone;

static std::string said_by(PhoneVoice &voice, size_t (PhoneVoice::*say)(uint8_t *))
{
    uint8_t bytes[LONGEST_MESSAGE];
    return text_of(bytes, (voice.*say)(bytes));
}

TEST(phone_voice_counts_its_messages)
{
    PhoneAndNode both;
    PhoneVoice voice(*both.node, both.clock);
    EXPECT_EQ(number_in(said_by(voice, &PhoneVoice::say_metadata), 1), 1u);
    EXPECT_EQ(number_in(said_by(voice, &PhoneVoice::say_own_node), 1), 2u);
}

TEST(phone_voice_says_times_in_utc)
{
    PhoneAndNode both;
    both.hear(ANNA, 5, "Hi");
    PhoneVoice voice(*both.node, both.clock);
    uint8_t bytes[LONGEST_MESSAGE];
    const Said text(text_of(bytes, voice.say_text(both.node->messages().newest(0), bytes)));
    EXPECT_EQ(number_in(text.part(Kind::Packet), 7), NOW_UTC);
    const Said node(text_of(bytes, voice.say_node(*both.node->nodes().find(ANNA), bytes)));
    EXPECT_EQ(number_in(node.part(Kind::NodeInfo), 5), NOW_UTC);
}

TEST(phone_voice_says_to_whom_a_text_was)
{
    PhoneAndNode both;
    both.hear(ANNA, 5, "For you", both.node->number());
    PhoneVoice voice(*both.node, both.clock);
    uint8_t bytes[LONGEST_MESSAGE];
    const Said text(text_of(bytes, voice.say_text(both.node->messages().newest(0), bytes)));
    EXPECT_EQ(number_in(text.part(Kind::Packet), 2), both.node->number());
}

TEST(phone_voice_says_also_that_there_is_no_error)
{
    PhoneAndNode both;
    PhoneVoice voice(*both.node, both.clock);
    uint8_t bytes[LONGEST_MESSAGE];
    EXPECT_TRUE(Said(text_of(bytes, voice.say_outcome(9, RoutingError::None, bytes))).is_outcome(9, RoutingError::None));
}

#endif
