#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_boot_marks.cpp
 * @brief Host tests for boot_marks: internal RAM after each step of start-up.
 */
#include "host_test.h"
#include "lifecycle_test_platform.h"

#include "../lifecycle/boot_marks.h"

static void fresh(void)
{
    boot_marks_clear();
    test_platform_clear_log();
}

TEST(boot_mark_keeps_step_time_and_ram)
{
    fresh();
    test_platform_set_ram(150000, 90000);
    boot_mark("board", 420);
    const boot_mark_t *marks = nullptr;
    EXPECT_TRUE(boot_marks(&marks) == 1);
    EXPECT_STREQ(marks[0].step, "board");
    EXPECT_TRUE(marks[0].ms == 420);
    EXPECT_TRUE(marks[0].ram.free == 150000);
    EXPECT_TRUE(marks[0].ram.largest == 90000);
}

TEST(boot_marks_log_nothing_until_asked)
{
    fresh();
    boot_mark("board", 420);
    EXPECT_STREQ(test_platform_log(), "");
}

TEST(boot_marks_log_each_step_with_the_change)
{
    fresh();
    test_platform_set_ram(150000, 90000);
    boot_mark("board", 420);
    test_platform_set_ram(129520, 70000);
    boot_mark("display", 812);
    test_platform_set_ram(130000, 70000);
    boot_mark("gui", 1300);
    boot_marks_log();
    EXPECT_STREQ(test_platform_log(),
                 "boot 'board': 420 ms free_internal=150000 largest_internal=90000\n"
                 "boot 'display': 812 ms free_internal=129520 largest_internal=70000 (-20480 this step)\n"
                 "boot 'gui': 1300 ms free_internal=130000 largest_internal=70000 (+480 this step)\n");
}

TEST(boot_marks_past_the_limit_are_dropped)
{
    fresh();
    for (int i = 0; i < BOOT_MARKS_MAX + 3; i++) boot_mark("step", (uint32_t)i);
    const boot_mark_t *marks = nullptr;
    EXPECT_TRUE(boot_marks(&marks) == BOOT_MARKS_MAX);
    EXPECT_TRUE(marks[BOOT_MARKS_MAX - 1].ms == BOOT_MARKS_MAX - 1);
}

TEST(boot_marks_clear_forgets_them)
{
    fresh();
    boot_mark("board", 1);
    boot_marks_clear();
    EXPECT_TRUE(boot_marks(nullptr) == 0);
}

#endif /* LIFECYCLE_HOST_TEST */
