#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  own_name_test.cpp
 * @brief When the watch says its name.
 */
#include "services/mesh/own_name.h"

#include "fake_mesh.h"
#include "tools/host_test.h"

using namespace mesh;

namespace {

struct Named {
    explicit Named(uint32_t now_ms = 1000) { s_mesh_test_ms = now_ms; }

    void wait(uint32_t ms) { s_mesh_test_ms += ms; }
    void say(uint32_t packet)
    {
        name.waits_as(packet);
        name.done(packet, true);
    }

    RadioUse use;
    OwnName name{ use, mesh_test_clock };
};

}   // namespace

TEST(mesh_own_name_is_due_at_first_and_every_three_hours)
{
    Named watch;
    EXPECT_TRUE(watch.name.is_due());
    watch.say(1);
    EXPECT_FALSE(watch.name.is_due());
    watch.wait(OwnName::SAID_EVERY_MS - 1);
    EXPECT_FALSE(watch.name.is_due());
    watch.wait(1);
    EXPECT_TRUE(watch.name.is_due());
}

TEST(mesh_own_name_is_not_due_again_for_the_next_node)
{
    Named watch;
    watch.say(1);
    watch.wait(1000);
    EXPECT_FALSE(OwnName(watch.use, mesh_test_clock).is_due());
}

/* The clock starts again at 0 after 49 days. */
TEST(mesh_own_name_is_due_in_time_when_the_clock_starts_again)
{
    Named watch(UINT32_MAX - 1000);
    watch.say(1);
    watch.wait(5000);
    EXPECT_FALSE(watch.name.is_due());
    watch.wait(OwnName::SAID_EVERY_MS);
    EXPECT_TRUE(watch.name.is_due());
}

TEST(mesh_own_name_that_changes_is_said_again_a_moment_later)
{
    Named watch;
    watch.say(1);
    watch.name.changed();
    EXPECT_FALSE(watch.name.is_due());
    watch.wait(OwnName::PUT_OFF_MS);
    EXPECT_TRUE(watch.name.is_due());
}

TEST(mesh_own_name_that_was_sent_after_it_changed_is_the_old_one)
{
    Named watch;
    watch.name.waits_as(1);
    watch.name.changed();
    watch.name.done(1, true);
    watch.wait(OwnName::PUT_OFF_MS);
    EXPECT_TRUE(watch.name.is_due());
}

TEST(mesh_own_name_does_not_care_about_other_packets)
{
    Named watch;
    watch.name.done(7, true);
    EXPECT_TRUE(watch.name.is_due());
    watch.name.waits_as(1);
    watch.name.done(7, true);
    watch.name.done(7, false);
    EXPECT_TRUE(watch.name.is_due());
}

TEST(mesh_own_name_that_is_lost_waits_twice_as_long_each_time_up_to_ten_minutes)
{
    Named watch;
    uint32_t wait_ms = OwnName::PUT_OFF_MS;
    for (uint32_t packet = 1; packet < 12; packet++) {
        watch.name.waits_as(packet);
        watch.name.done(packet, false);
        watch.wait(wait_ms - 1);
        EXPECT_FALSE(watch.name.is_due());
        watch.wait(1);
        EXPECT_TRUE(watch.name.is_due());
        wait_ms = std::min(wait_ms * 2, OwnName::NOT_AGAIN_MS);
    }
    watch.say(100);
    watch.wait(OwnName::SAID_EVERY_MS);
    EXPECT_TRUE(watch.name.is_due());               /* that it went out ends the waiting */
}

TEST(mesh_own_name_is_due_for_who_asks_unless_it_was_just_said)
{
    Named watch;
    watch.say(1);
    watch.wait(OwnName::NOT_AGAIN_MS - 1);
    watch.name.was_asked_for();
    EXPECT_FALSE(watch.name.is_due());
    watch.wait(1);
    EXPECT_FALSE(watch.name.is_due());              /* that question is not answered later */
    watch.name.was_asked_for();
    EXPECT_TRUE(watch.name.is_due());
    watch.name.forget_who_asked();
    EXPECT_FALSE(watch.name.is_due());
    watch.name.was_asked_for();
    watch.say(2);
    EXPECT_FALSE(watch.name.is_due());
}
#endif
