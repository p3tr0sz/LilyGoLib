#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  running_work_test.cpp
 * @brief Host tests for what goes on when a person wants to end the watch, and what the low battery makes of it.
 */
#include "tools/host_test.h"

#include <optional>
#include <thread>
#include <type_traits>
#include <vector>

/* On the watch Arduino.h may come first, and this is a macro of it: a function of that name would not compile there. */
#define bit(b) (1UL << (b))
#include "services/power/power.h"
#undef bit

static WorkSet set_of(std::initializer_list<RunningWork> all)
{
    WorkSet set;
    for (const RunningWork work : all) set.add(work);
    return set;
}

TEST(work_set_knows_what_is_in_it)
{
    const WorkSet two = set_of({ RunningWork::Update, RunningWork::Recording });
    EXPECT_TRUE(two.has(RunningWork::Update) && two.has(RunningWork::Recording));
    EXPECT_FALSE(two.has(RunningWork::Transfer));
    EXPECT_TRUE(two.has_all_of(set_of({ RunningWork::Update })));
    EXPECT_TRUE(two.has_all_of({}));
    EXPECT_FALSE(two.has_all_of(set_of({ RunningWork::Transfer })));
    EXPECT_FALSE(set_of({ RunningWork::Update }).has_all_of(two));
    EXPECT_TRUE(WorkSet().is_empty());
    EXPECT_FALSE(two.is_empty());

    WorkSet all = set_of({ RunningWork::Transfer });
    all.add(two);
    EXPECT_TRUE(all == set_of({ RunningWork::Update, RunningWork::Transfer, RunningWork::Recording }));
    EXPECT_TRUE(WorkSet::all() == all);
}

TEST(running_work_is_told_until_the_last_of_its_kind_has_ended)
{
    EXPECT_TRUE(running_work().is_empty());
    std::optional<PowerStaysOn> upload(RunningWork::Transfer), copy(RunningWork::Transfer), update(RunningWork::Update);
    EXPECT_TRUE(running_work() == set_of({ RunningWork::Transfer, RunningWork::Update }));
    upload.reset();
    EXPECT_TRUE(running_work() == set_of({ RunningWork::Transfer, RunningWork::Update }));
    copy.reset();
    EXPECT_TRUE(running_work() == set_of({ RunningWork::Update }));
    update.reset();
    EXPECT_TRUE(running_work().is_empty());
}

/* A track is recorded for hours, and the battery does not last for ever. */
TEST(running_work_that_only_warns_does_not_hold_up_the_low_battery)
{
    const WorkInProgress track(RunningWork::Recording);
    EXPECT_TRUE(running_work() == set_of({ RunningWork::Recording }));
    EXPECT_TRUE(power_may_go_off());
    const PowerStaysOn upload(RunningWork::Transfer);
    EXPECT_FALSE(power_may_go_off());
}

TEST(running_work_ends_with_whoever_did_it_also_after_an_error)
{
    try {
        const PowerStaysOn until_written(RunningWork::Update);
        throw 1;
    } catch (int) {
    }
    EXPECT_TRUE(running_work().is_empty());
    EXPECT_TRUE(power_may_go_off());
}

TEST(running_work_of_many_tasks_at_once_is_counted_right)
{
    std::vector<std::thread> tasks;
    for (const RunningWork work : { RunningWork::Update, RunningWork::Transfer, RunningWork::Recording }) {
        tasks.emplace_back([work] {
            for (int i = 0; i < 1000; i++) {
                const WorkInProgress one(work);
                EXPECT_TRUE(running_work().has(work));
            }
        });
    }
    for (std::thread &task : tasks) task.join();
    EXPECT_TRUE(running_work().is_empty());
}

static_assert(!std::is_copy_constructible_v<WorkInProgress> && !std::is_copy_assignable_v<WorkInProgress>
                  && !std::is_default_constructible_v<WorkInProgress> && !std::is_default_constructible_v<PowerStaysOn>,
              "a copy would give back what it never took, and nobody may forget to say what it is");
#endif /* LIFECYCLE_HOST_TEST */
