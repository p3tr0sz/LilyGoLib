#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_resource_gate_retry.cpp
 * @brief Host tests for resource_gate_retry(): a runner that is wanted and did not start is tried again every 5 s, only
 *        for as long as it is wanted and not hushed, and the log says so once.
 */
#include "host_test.h"
#include "lifecycle_test_gate_fixture.h"

namespace {

/* A gate that is wanted while its runner refuses to start, polled once at `start_ms`. */
struct WaitingGate : gated_fake {
    explicit WaitingGate(uint32_t start_ms = 1000)
    {
        runner.refuse = true;
        runner.refusal = "No memory.";
        resource_gate_want(&gate, &error);
        resource_gate_retry(&gate, start_ms);
        fake_calls_clear();
    }
};

}  // namespace

TEST(runner_that_did_not_start_is_tried_again_every_5_s_until_it_runs)
{
    WaitingGate f;
    resource_gate_retry(&f.gate, 5999);
    EXPECT_STREQ(fake_calls(), "");
    resource_gate_retry(&f.gate, 6000);
    EXPECT_STREQ(fake_calls(), "!R");
    resource_gate_retry(&f.gate, 6001);
    resource_gate_retry(&f.gate, 10999);
    EXPECT_STREQ(fake_calls(), "!R");
    f.runner.refuse = false;
    resource_gate_retry(&f.gate, 11000);
    EXPECT_TRUE(resource_gate_running(&f.gate));
    resource_gate_retry(&f.gate, 60000);
    EXPECT_STREQ(fake_calls(), "!R +R");
}

TEST(retries_log_the_failure_once_and_the_return_once)
{
    WaitingGate f;
    for (uint32_t now = 6000; now < 60000; now += 5000) resource_gate_retry(&f.gate, now);
    EXPECT_STREQ(test_platform_log(), "R stayed off: No memory.\n");
    f.runner.refuse = false;
    resource_gate_retry(&f.gate, 70000);
    EXPECT_STREQ(test_platform_log(), "R stayed off: No memory.\nR is back.\n");
}

TEST(retry_ends_with_the_last_want)
{
    WaitingGate f;
    f.runner.refuse = false;
    resource_gate_unwant(&f.gate);                       /* the person switched it off */
    for (uint32_t now = 6000; now < 60000; now += 5000) resource_gate_retry(&f.gate, now);
    EXPECT_STREQ(fake_calls(), "");
    test_platform_clear_log();
    resource_gate_want(&f.gate, &f.error);
    EXPECT_STREQ(fake_calls(), "+R");
    EXPECT_STREQ(test_platform_log(), "");               /* a new start, not a return */
}

TEST(nothing_is_tried_while_hushed)
{
    WaitingGate f;
    EXPECT_TRUE(resource_gate_hush(&f.gate, "Bluetooth", &f.error));
    for (uint32_t now = 6000; now < 60000; now += 5000) resource_gate_retry(&f.gate, now);
    EXPECT_STREQ(fake_calls(), "");
    resource_gate_unhush(&f.gate, "Bluetooth");          /* tried at once, refused, and the 5 s start again */
    resource_gate_retry(&f.gate, 60000);
    resource_gate_retry(&f.gate, 64999);
    EXPECT_STREQ(fake_calls(), "!R");
    resource_gate_retry(&f.gate, 65000);
    EXPECT_STREQ(fake_calls(), "!R !R");
}

TEST(each_pause_has_its_own_line_in_the_log)
{
    WaitingGate f;
    test_platform_clear_log();
    for (int i = 0; i < 2; i++) {
        resource_gate_hush(&f.gate, "Bluetooth", &f.error);
        resource_gate_unhush(&f.gate, "Bluetooth");
    }
    EXPECT_STREQ(test_platform_log(), "R stayed off after Bluetooth: No memory.\nR stayed off after Bluetooth: No memory.\n");
}

TEST(requirement_that_starts_the_runner_ends_the_retries)
{
    WaitingGate f;
    f.runner.refuse = false;
    EXPECT_TRUE(resource_gate_require(&f.gate, &f.error));
    resource_gate_retry(&f.gate, 6000);
    resource_gate_retry(&f.gate, 12000);
    EXPECT_STREQ(fake_calls(), "+R");
}

TEST(nothing_is_tried_for_a_gate_that_runs_or_that_nobody_wants)
{
    gated_fake f;
    for (uint32_t now = 0; now < 20000; now += 1000) resource_gate_retry(&f.gate, now);
    EXPECT_STREQ(fake_calls(), "");
    resource_gate_want(&f.gate, &f.error);
    for (uint32_t now = 20000; now < 40000; now += 1000) resource_gate_retry(&f.gate, now);
    EXPECT_STREQ(fake_calls(), "+R");
}

TEST(retry_works_when_the_clock_starts_again_at_0)
{
    WaitingGate f(UINT32_MAX - 1000);
    resource_gate_retry(&f.gate, 3998);
    EXPECT_STREQ(fake_calls(), "");
    resource_gate_retry(&f.gate, 3999);
    EXPECT_STREQ(fake_calls(), "!R");
}

#endif /* LIFECYCLE_HOST_TEST */
