#if defined(LIFECYCLE_HOST_TEST)
#include "phone_side.h"

using namespace mesh_phone;

static std::vector<Said> all_of(Answers &answers, PhoneAndNode &both)
{
    PhoneVoice voice(*both.node, both.clock);
    std::vector<Said> said;
    uint8_t bytes[LONGEST_MESSAGE];
    while (const size_t size = answers.next(voice, bytes)) said.emplace_back(text_of(bytes, size));
    return said;
}

TEST(answers_come_in_their_order)
{
    PhoneAndNode both;
    Answers answers;
    answers.add({ About::Taken, 8, 0 });
    answers.add({ About::Outcome, 8, 6 });
    const auto said = all_of(answers, both);
    EXPECT_EQ(said.size(), size_t{ 2 });
    EXPECT_EQ(number_in(said[0].part(Kind::QueueStatus), 4), 8u);
    EXPECT_TRUE(said[1].is_outcome(8, RoutingError::NoSuchChannel));
}

TEST(answers_have_room_again_when_they_were_read)
{
    PhoneAndNode both;
    Answers answers;
    for (int round = 0; round < 3; round++) {
        for (uint32_t i = 0; i < Answers::MOST + 2; i++) answers.add({ About::Taken, i + 1, 0 });
        EXPECT_EQ(answers.room(), size_t{ 0 });
        EXPECT_EQ(all_of(answers, both).size(), Answers::MOST);
        EXPECT_EQ(answers.room(), Answers::MOST);
    }
}

TEST(answers_pass_over_a_node_that_is_gone)
{
    PhoneAndNode both;
    Answers answers;
    answers.add({ About::Node, 0, ANNA });
    answers.add({ About::Taken, 1, 0 });
    EXPECT_EQ(all_of(answers, both).size(), size_t{ 1 });
}

TEST(answers_to_a_question_are_packets_and_the_others_are_not)
{
    PhoneAndNode both;
    Answers answers;
    answers.add({ About::Config, 9, 6 });
    answers.add({ About::Config, 0, 6 });
    const auto said = all_of(answers, both);
    EXPECT_TRUE(said[0].is(Kind::Packet) && said[0].answers() == 9 && field_in(bytes_in(said[0].payload(), 6), 6));
    EXPECT_TRUE(said[1].is(Kind::Config));
}

#endif
