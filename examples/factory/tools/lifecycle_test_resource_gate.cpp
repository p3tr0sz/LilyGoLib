#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_resource_gate.cpp
 * @brief Host tests for resource_gate wants and requirements: the runner runs while the gate is
 *        held, a start failure fails a requirement and leaves a want waiting, and each kind also works as a
 *        resource. Hushes: lifecycle_test_resource_gate_hush.cpp, retry: lifecycle_test_resource_gate_retry.cpp.
 */
#include "host_test.h"
#include "lifecycle_test_gate_fixture.h"

TEST(want_starts_the_runner)
{
    gated_fake f;
    EXPECT_TRUE(resource_gate_want(&f.gate, &f.error));
    EXPECT_STREQ(fake_calls(), "+R");
    EXPECT_TRUE(resource_gate_running(&f.gate));
    EXPECT_EQ(f.gate.wanted, 1);
    EXPECT_STREQ(f.error.message, "");
}

TEST(more_wants_only_count_and_the_last_unwant_stops_it)
{
    gated_fake f;
    resource_gate_want(&f.gate, &f.error);
    resource_gate_want(&f.gate, &f.error);
    resource_gate_unwant(&f.gate);
    EXPECT_STREQ(fake_calls(), "+R");
    EXPECT_TRUE(resource_gate_running(&f.gate));
    resource_gate_unwant(&f.gate);
    EXPECT_STREQ(fake_calls(), "+R -R");
    EXPECT_FALSE(resource_gate_running(&f.gate));
    EXPECT_EQ(f.gate.wanted, 0);
    EXPECT_EQ(f.runner.acquired, 0);
}

TEST(unwant_and_unrequire_without_a_holder_do_nothing)
{
    gated_fake f;
    resource_gate_unwant(&f.gate);
    resource_gate_unrequire(&f.gate);
    EXPECT_STREQ(fake_calls(), "");
    EXPECT_EQ(f.gate.wanted, 0);
    EXPECT_EQ(f.gate.required, 0);
}

TEST(require_runs_it_while_held)
{
    gated_fake f;
    EXPECT_TRUE(resource_gate_require(&f.gate, &f.error));
    EXPECT_TRUE(resource_gate_want(&f.gate, &f.error));
    resource_gate_unwant(&f.gate);
    EXPECT_STREQ(fake_calls(), "+R");                    /* the requirement keeps it up */
    resource_gate_unrequire(&f.gate);
    EXPECT_STREQ(fake_calls(), "+R -R");
    EXPECT_EQ(f.gate.required, 0);
}

TEST(a_requirement_that_cannot_start_the_runner_is_not_counted_and_says_why)
{
    gated_fake f;
    f.runner.refuse = true;
    f.runner.refusal = "Not enough memory for Wi-Fi (12 KB free).";
    EXPECT_FALSE(resource_gate_require(&f.gate, &f.error));
    EXPECT_STREQ(f.error.message, "Not enough memory for Wi-Fi (12 KB free).");
    EXPECT_EQ(f.gate.required, 0);
    EXPECT_FALSE(resource_gate_running(&f.gate));
    resource_gate_unrequire(&f.gate);                    /* nothing is held to give back */
    EXPECT_STREQ(fake_calls(), "!R");
    EXPECT_STREQ(test_platform_log(), "");               /* the caller has the reason */
}

TEST(a_want_that_cannot_start_the_runner_waits)
{
    gated_fake f;
    f.runner.refuse = true;
    f.runner.refusal = "Not enough memory.";
    EXPECT_TRUE(resource_gate_want(&f.gate, &f.error));
    EXPECT_STREQ(f.error.message, "");
    EXPECT_EQ(f.gate.wanted, 1);
    EXPECT_FALSE(resource_gate_running(&f.gate));
    EXPECT_STREQ(test_platform_log(), "R stayed off: Not enough memory.\n");
    resource_gate_unwant(&f.gate);
    EXPECT_STREQ(fake_calls(), "!R");                    /* what never ran is not stopped */
}

TEST(a_runner_that_fails_silently_couldnt_start)
{
    gated_fake f;
    f.runner.refuse = true;                              /* no refusal message */
    resource_error_set(&f.error, "left over");
    EXPECT_FALSE(resource_gate_require(&f.gate, &f.error));
    EXPECT_STREQ(f.error.message, "R couldn't start.");
    EXPECT_FALSE(resource_gate_require(&f.gate, nullptr));   /* a NULL error is allowed */
    EXPECT_TRUE(resource_gate_want(&f.gate, nullptr));
    EXPECT_STREQ(test_platform_log(), "R stayed off: R couldn't start.\n");
}

TEST(counts_never_wrap)
{
    gated_fake f;
    for (int i = 0; i < 255; i++) resource_gate_want(&f.gate, &f.error);
    EXPECT_FALSE(resource_gate_want(&f.gate, &f.error));
    EXPECT_STREQ(f.error.message, "R is busy.");
    EXPECT_EQ(f.gate.wanted, 255);
    for (int i = 0; i < 255; i++) resource_gate_require(&f.gate, &f.error);
    EXPECT_FALSE(resource_gate_require(&f.gate, &f.error));
    EXPECT_EQ(f.gate.required, 255);
    EXPECT_STREQ(fake_calls(), "+R");
}

TEST(the_kinds_as_resources)
{
    gated_fake f;
    f.runner.resource.name = "Wi-Fi";
    const app_resource_t wanted = { "Wi-Fi", resource_gate_want_acquire, resource_gate_want_release, &f.gate };
    const app_resource_t required = { "Wi-Fi", resource_gate_require_acquire, resource_gate_require_release, &f.gate };
    const app_resource_t hushed = { "Bluetooth", resource_gate_hush_acquire, resource_gate_hush_release, &f.gate };

    EXPECT_TRUE(wanted.acquire(&wanted, &f.error));       /* boot */
    EXPECT_TRUE(wanted.acquire(&wanted, &f.error));       /* the web desktop: the same resource */
    EXPECT_EQ(f.gate.wanted, 2);
    EXPECT_TRUE(hushed.acquire(&hushed, &f.error));       /* hushes in its own name */
    EXPECT_STREQ(resource_gate_hushed_by(&f.gate), "Bluetooth");
    EXPECT_FALSE(required.acquire(&required, &f.error));
    EXPECT_STREQ(f.error.message, "Wi-Fi is paused while Bluetooth is on.");
    hushed.release(&hushed);
    EXPECT_TRUE(required.acquire(&required, &f.error));
    required.release(&required);
    wanted.release(&wanted);
    wanted.release(&wanted);
    EXPECT_STREQ(fake_calls(), "+Wi-Fi -Wi-Fi +Wi-Fi -Wi-Fi");
}

#endif /* LIFECYCLE_HOST_TEST */
