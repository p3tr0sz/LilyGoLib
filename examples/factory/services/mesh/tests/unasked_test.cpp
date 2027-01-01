#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  unasked_test.cpp
 * @brief What the watch says by itself: when it may, and what is taken back.
 */
#include "services/mesh/unasked.h"

#include "services/mesh/air_time.h"
#include "fake_mesh.h"
#include "tools/host_test.h"

using namespace mesh;

static constexpr NodeNumber ANNA = 0xa1b2c3d4, BEN = 0x0badcafe;

namespace {

struct Speaker {
    Speaker() { s_mesh_test_ms = 1000; }

    void add(uint32_t packet)
    {
        OutgoingPacket outgoing = {};
        outgoing.id = packet;
        outgoing.length = 20;
        EXPECT_TRUE(transmitter.add(outgoing));
    }

    /* One of `parts` of what an hour allows. */
    void use_up(uint32_t parts) { duty.sent(s_mesh_test_ms, 36 * 1000 * plan.region.duty_cycle_percent / parts); }

    Settings settings = { names_from("Anna", "AN", 1), Presence::Announced, Listening::WhileOpen };
    FakeRadio radio;
    RadioPlan plan = long_fast_in_europe();
    DutyCycle duty;
    Transmitter transmitter{ radio, plan, duty, mesh_test_clock, mesh_test_random };
    Unasked unasked{ settings, transmitter, mesh_test_clock };
};

}   // namespace

TEST(mesh_silent_watch_may_say_nothing_by_itself)
{
    Speaker watch;
    EXPECT_TRUE(watch.unasked.may_say_name() && watch.unasked.may_confirm() && watch.unasked.may_ask_for_names(Node()));
    watch.settings.presence = Presence::Silent;
    EXPECT_FALSE(watch.unasked.may_say_name() || watch.unasked.may_confirm() || watch.unasked.may_ask_for_names(Node()));
}

TEST(mesh_confirmations_stop_before_the_names_do)
{
    Speaker watch;
    watch.use_up(4);
    EXPECT_FALSE(watch.unasked.may_confirm());
    EXPECT_TRUE(watch.unasked.may_say_name());
    watch.use_up(4);
    EXPECT_FALSE(watch.unasked.may_say_name() || watch.unasked.may_ask_for_names(Node()));
}

TEST(mesh_watch_says_nothing_by_itself_while_something_waits)
{
    Speaker watch;
    watch.add(1);
    EXPECT_FALSE(watch.unasked.may_say_name() || watch.unasked.may_confirm());
}

TEST(mesh_names_are_asked_for_every_two_minutes_and_the_same_node_every_thirty)
{
    Speaker watch;
    Node anna, ben;
    watch.unasked.asked_for_names(anna);
    EXPECT_FALSE(watch.unasked.may_ask_for_names(ben));
    s_mesh_test_ms += Unasked::ASKS_EVERY_MS;
    EXPECT_TRUE(watch.unasked.may_ask_for_names(ben));
    EXPECT_FALSE(watch.unasked.may_ask_for_names(anna));
    s_mesh_test_ms += Unasked::SAME_NODE_AGAIN_MS;
    EXPECT_TRUE(watch.unasked.may_ask_for_names(anna));
}

TEST(mesh_only_what_was_said_last_and_to_that_node_is_taken_back)
{
    Speaker watch;
    EXPECT_FALSE(watch.unasked.drop().has_value());             /* nothing was said */
    watch.add(5);
    EXPECT_FALSE(watch.unasked.drop().has_value());             /* a person wrote that */
    watch.transmitter.give_up_one();
    watch.add(6);
    watch.unasked.said(6, ANNA);
    EXPECT_FALSE(watch.unasked.drop_for(BEN).has_value());
    const auto dropped = watch.unasked.drop_for(ANNA);
    EXPECT_TRUE(dropped && dropped->id == 6 && !dropped->was_sent && watch.transmitter.is_idle());
    watch.add(7);
    watch.unasked.said(7, EVERYBODY);
    EXPECT_TRUE(watch.unasked.drop().has_value());
}
#endif
