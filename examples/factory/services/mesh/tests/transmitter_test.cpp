#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  transmitter_test.cpp
 * @brief One packet after the other, on a channel that others use too.
 */
#include "services/mesh/transmitter.h"

#include "services/mesh/air_time.h"
#include "fake_mesh.h"
#include "tools/host_test.h"

using namespace mesh;

namespace {

constexpr uint32_t LONGEST_BUSY_WAIT_MS = 15000;

struct Sender {
    Sender()
    {
        s_mesh_test_ms = 1000;
        s_mesh_test_random = 1;
    }

    void add(uint32_t id, size_t length = 20)
    {
        OutgoingPacket packet = {};
        packet.id = id;
        packet.length = length;
        EXPECT_TRUE(transmitter.add(packet));
    }

    /* As the session does it. */
    void run(uint32_t ms)
    {
        LoraPacket heard;
        for (uint32_t done = 0; done < ms; done += 50) {
            s_mesh_test_ms += 50;
            note(transmitter.radio_said(radio.poll(heard)));
            note(transmitter.tick());
        }
    }

    void note(const std::optional<Finished> &finished)
    {
        if (finished) last_reason = finished->why_not;
        if (finished) log += (finished->was_sent ? "sent" : "lost") + std::to_string(finished->id) + " ";
    }

    FakeRadio radio;
    RadioPlan plan = long_fast_in_europe();
    DutyCycle duty;
    Transmitter transmitter{ radio, plan, duty, mesh_test_clock, mesh_test_random };
    std::string log;
    WhyNotSent last_reason = WhyNotSent::Unknown;
};

}   // namespace

TEST(mesh_transmitter_sends_in_the_order_given)
{
    Sender sender;
    for (uint32_t id = 1; id <= Transmitter::MOST; id++) sender.add(id);
    EXPECT_FALSE(sender.transmitter.add({}));
    sender.run(1000);
    EXPECT_EQ(sender.log, "sent1 sent2 sent3 sent4 ");
    EXPECT_TRUE(sender.transmitter.is_idle());
    EXPECT_EQ(sender.duty.used_ms(s_mesh_test_ms), 4 * air_time_ms(sender.plan.modem, 20));
}

TEST(mesh_transmitter_waits_while_somebody_else_talks)
{
    Sender sender;
    sender.radio.is_busy = true;
    sender.add(1);
    sender.run(5000);
    EXPECT_EQ(sender.radio.looks, 0);
    sender.radio.is_busy = false;
    sender.radio.answers = false;
    sender.run(LONGEST_BUSY_WAIT_MS);
    EXPECT_EQ(sender.radio.looks, 1);
    sender.radio.events.push_back(LoraEvent::ChannelBusy);
    sender.run(50);
    EXPECT_TRUE(sender.radio.sent.empty());
    sender.radio.answers = true;
    sender.run(LONGEST_BUSY_WAIT_MS);
    EXPECT_EQ(sender.log, "sent1 ");
}

TEST(mesh_transmitter_tries_again_when_the_radio_refuses)
{
    Sender sender;
    sender.radio.can_send = false;
    sender.add(1);
    sender.run(1000);
    EXPECT_EQ(sender.log, "");
    EXPECT_EQ(sender.duty.used_ms(s_mesh_test_ms), 0u);
    sender.radio.can_send = true;
    sender.run(LONGEST_BUSY_WAIT_MS);
    EXPECT_EQ(sender.log, "sent1 ");
}

TEST(mesh_transmitter_stays_below_what_an_hour_allows)
{
    Sender sender;
    sender.duty.sent(s_mesh_test_ms, 6 * 60 * 1000);
    sender.add(1);
    sender.run(1000);
    EXPECT_TRUE(sender.transmitter.has_used_its_time());
    EXPECT_EQ(sender.radio.looks, 0);
    sender.run(Transmitter::LONGEST_WAIT_MS);
    EXPECT_EQ(sender.log, "lost1 ");
    EXPECT_FALSE(sender.transmitter.has_used_its_time());
}

TEST(mesh_transmitter_leaves_half_of_the_hour_to_people)
{
    Sender sender;
    EXPECT_TRUE(sender.transmitter.has_time_to_spare());
    sender.add(1);
    EXPECT_FALSE(sender.transmitter.has_time_to_spare());
    sender.run(1000);
    sender.duty.sent(s_mesh_test_ms, 3 * 60 * 1000);
    EXPECT_FALSE(sender.transmitter.has_time_to_spare());
    sender.add(2);
    sender.run(1000);
    EXPECT_EQ(sender.log, "sent1 sent2 ");
}

TEST(mesh_transmitter_counts_the_time_of_a_packet_the_radio_lost)
{
    Sender sender;
    sender.radio.answers = false;
    sender.add(1);
    sender.run(1000);
    EXPECT_EQ(sender.radio.looks, 1);
    sender.radio.events.push_back(LoraEvent::ChannelFree);
    sender.run(50);
    EXPECT_TRUE(sender.transmitter.is_on_air());
    sender.radio.events.push_back(LoraEvent::NotSent);
    sender.run(50);
    EXPECT_EQ(sender.log, "lost1 ");
    EXPECT_TRUE(sender.duty.used_ms(s_mesh_test_ms) > 0);
}

TEST(mesh_transmitter_gives_up_everything_one_by_one)
{
    Sender sender;
    sender.add(1);
    sender.add(2);
    while (!sender.transmitter.is_idle()) sender.note(sender.transmitter.give_up_one());
    EXPECT_EQ(sender.log, "lost1 lost2 ");
    EXPECT_FALSE(sender.transmitter.give_up_one().has_value());
}

TEST(mesh_transmitter_drops_the_packet_that_waits_first)
{
    Sender sender;
    EXPECT_FALSE(sender.transmitter.drop(1).has_value());
    sender.add(1);
    sender.add(2);
    EXPECT_FALSE(sender.transmitter.drop(2).has_value());
    sender.note(sender.transmitter.drop(1));
    sender.run(1000);
    EXPECT_EQ(sender.log, "lost1 sent2 ");
}
TEST(mesh_transmitter_says_why_it_gave_up)
{
    Sender sender;
    sender.duty.sent(s_mesh_test_ms, 60 * 60 * 1000);
    sender.add(1);
    sender.add(2);
    sender.run(Transmitter::LONGEST_WAIT_MS + 1000);
    EXPECT_EQ(sender.log, "lost1 lost2 ");
    EXPECT_TRUE(sender.last_reason == WhyNotSent::HourIsUsed);
    sender.add(3);
    EXPECT_TRUE(sender.transmitter.give_up_one()->why_not == WhyNotSent::RadioIsOff);
}

TEST(mesh_transmitter_does_not_blame_the_hour_for_a_busy_channel)
{
    Sender sender;
    sender.add(1);
    s_mesh_test_ms += Transmitter::LONGEST_WAIT_MS + 1;
    sender.note(sender.transmitter.tick());
    EXPECT_EQ(sender.log, "lost1 ");
    EXPECT_TRUE(sender.last_reason == WhyNotSent::Unknown);
}

#endif
