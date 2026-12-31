#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  crash_trail_test.cpp
 * @brief Host tests for CrashTrail: what one run leaves for the next.
 */
#include "tools/host_test.h"

#include "services/crash_log/crash_trail.h"

#include <cstring>

TEST(crash_trail_gives_the_next_run_what_the_last_one_did)
{
    CrashTrailMemory memory = {};
    CrashTrail last(memory);
    last.step("falls asleep", 100);
    last.step("woken by the radio", 5100);
    last.doing("display");
    last.circumstances({ 81920, 61440, 63, true });

    const CrashTrail next(memory);
    EXPECT_EQ(next.former().steps.size(), 2u);
    EXPECT_STREQ(next.former().steps[0].what, "falls asleep");
    EXPECT_EQ(next.former().steps[1].at_ms, 5100u);
    EXPECT_EQ(next.former().doing, "display");
    EXPECT_EQ(next.former().circumstances->battery_percent, 63);
}

TEST(crash_trail_begins_anew_in_each_run)
{
    CrashTrailMemory memory = {};
    CrashTrail(memory).step("old", 1);
    CrashTrail(memory).step("new", 1);
    const CrashTrail third(memory);
    EXPECT_EQ(third.former().steps.size(), 1u);
    EXPECT_STREQ(third.former().steps[0].what, "new");
    EXPECT_FALSE(third.former().circumstances.has_value());
}

TEST(crash_trail_keeps_the_last_sixteen_steps_oldest_first)
{
    CrashTrailMemory memory = {};
    CrashTrail trail(memory);
    for (uint32_t i = 0; i < 20; i++) trail.step(std::to_string(i).c_str(), i);
    const CrashTrail next(memory);
    EXPECT_EQ(next.former().steps.size(), 16u);
    EXPECT_STREQ(next.former().steps.front().what, "4");
    EXPECT_STREQ(next.former().steps.back().what, "19");
}

TEST(crash_trail_takes_nothing_from_memory_that_was_without_power)
{
    CrashTrailMemory memory;
    memset(static_cast<void *>(&memory), 0xa5, sizeof(memory));
    memory.has_circumstances = false;
    const CrashTrail trail(memory);
    EXPECT_TRUE(trail.former().steps.empty());
    EXPECT_EQ(trail.former().doing, "");
}

TEST(crash_trail_cuts_long_texts_and_repairs_damaged_ones)
{
    CrashTrailMemory memory = {};
    CrashTrail trail(memory);
    trail.step(std::string(100, 'x').c_str(), 1);
    trail.step(nullptr, 2);
    trail.step("abc", 3);
    memory.steps[2].what[1] = '\n';
    memset(memory.doing, 'y', sizeof(memory.doing));
    const CrashTrail next(memory);
    EXPECT_EQ(std::string(next.former().steps[0].what), std::string(31, 'x'));
    EXPECT_STREQ(next.former().steps[1].what, "");
    EXPECT_STREQ(next.former().steps[2].what, "a?c");
    EXPECT_EQ(next.former().doing, std::string(15, 'y'));
}

#endif /* LIFECYCLE_HOST_TEST */
