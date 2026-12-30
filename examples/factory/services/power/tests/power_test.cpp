#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  power_test.cpp
 * @brief Host tests for who keeps the watch from switching itself off.
 */
#include "tools/host_test.h"

#include "services/power/power.h"

#include <memory>
#include <thread>
#include <type_traits>
#include <vector>

TEST(power_may_go_off_when_nobody_needs_the_watch)
{
    EXPECT_TRUE(power_may_go_off());
}

TEST(power_stays_on_until_the_last_holder_is_gone_in_any_order)
{
    auto upload = std::make_unique<PowerStaysOn>(RunningWork::Transfer), copy = std::make_unique<PowerStaysOn>(RunningWork::Transfer);
    upload.reset();
    EXPECT_FALSE(power_may_go_off());
    copy.reset();
    EXPECT_TRUE(power_may_go_off());
}

TEST(power_may_go_off_after_many_tasks_have_written_at_once)
{
    std::vector<std::thread> tasks;
    for (int i = 0; i < 4; i++) {
        tasks.emplace_back([] {
            for (int file = 0; file < 1000; file++) {
                const PowerStaysOn until_written(RunningWork::Transfer);
                EXPECT_FALSE(power_may_go_off());
            }
        });
    }
    for (std::thread &task : tasks) task.join();
    EXPECT_TRUE(power_may_go_off());
}

static_assert(!std::is_copy_constructible_v<PowerStaysOn> && !std::is_copy_assignable_v<PowerStaysOn>,
              "a copy would give back what it never took");
#endif /* LIFECYCLE_HOST_TEST */
