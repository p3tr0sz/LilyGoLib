#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_host_test.cpp
 * @brief Entry point of the app-lifecycle host tests (tools/run_lifecycle_host_test.sh).
 *
 * Each block's tests live in their own tools/lifecycle_test_<block>.cpp and register themselves
 * with TEST(); this file only runs them. `--deliberate-failure` runs one failing check instead, and
 * `--deliberate-hang` hangs, so the script can prove that either makes the run exit non-zero.
 */
#include "host_test.h"

TEST(passing_checks_do_not_fail)
{
    const int before = host_test_failures();
    EXPECT_TRUE(true);
    EXPECT_FALSE(false);
    EXPECT_EQ(2, 1 + 1);
    EXPECT_STREQ("lease", "lease");
    EXPECT_EQ(before, host_test_failures());
}

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "--deliberate-failure") == 0) {
        host_test_current() = "deliberate_failure";
        EXPECT_EQ(1, 2);
        return host_test_exit_code();
    }
    if (argc > 1 && strcmp(argv[1], "--deliberate-hang") == 0) {
        host_test_limit_time(1);
        for (;;) pause();
    }
    return host_test_run_all();
}

#endif /* LIFECYCLE_HOST_TEST */
