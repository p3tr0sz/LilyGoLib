#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_resource_gate_hush.cpp
 * @brief Host tests for resource_gate hushes: they stop the runner and bring it back for the
 *        waiting wants, nest by name, exclude hard holders both ways, and a runner that can't
 *        come back keeps the wants waiting.
 */
#include "host_test.h"
#include "lifecycle_test_gate_fixture.h"

#include "../lifecycle/resource_chain.h"

TEST(hush_stops_it_and_unhush_restarts_it)
{
    gated_fake f;
    resource_gate_want(&f.gate, &f.error);
    EXPECT_TRUE(resource_gate_hush(&f.gate, "Bluetooth", &f.error));
    EXPECT_STREQ(fake_calls(), "+R -R");
    EXPECT_FALSE(resource_gate_running(&f.gate));
    EXPECT_EQ(f.gate.wanted, 1);                         /* the want waits */
    EXPECT_STREQ(resource_gate_hushed_by(&f.gate), "Bluetooth");
    resource_gate_unhush(&f.gate, "Bluetooth");
    EXPECT_STREQ(fake_calls(), "+R -R +R");
    EXPECT_TRUE(resource_gate_running(&f.gate));
    EXPECT_TRUE(resource_gate_hushed_by(&f.gate) == nullptr);
}

TEST(a_want_while_hushed_waits_for_the_unhush)
{
    gated_fake f;
    resource_gate_hush(&f.gate, "Bluetooth", &f.error);
    EXPECT_TRUE(resource_gate_want(&f.gate, &f.error));
    EXPECT_STREQ(fake_calls(), "");
    EXPECT_FALSE(resource_gate_running(&f.gate));
    EXPECT_EQ(f.gate.wanted, 1);
    resource_gate_unhush(&f.gate, "Bluetooth");
    EXPECT_STREQ(fake_calls(), "+R");
}

TEST(a_want_given_back_while_hushed_leaves_it_stopped)
{
    gated_fake f;
    resource_gate_want(&f.gate, &f.error);
    resource_gate_hush(&f.gate, "Bluetooth", &f.error);
    resource_gate_unwant(&f.gate);
    resource_gate_unhush(&f.gate, "Bluetooth");
    EXPECT_STREQ(fake_calls(), "+R -R");                 /* nobody wants it any more */
    EXPECT_FALSE(resource_gate_running(&f.gate));
}

TEST(hush_and_unhush_without_holders_start_nothing)
{
    gated_fake f;
    EXPECT_TRUE(resource_gate_hush(&f.gate, "Bluetooth", &f.error));
    resource_gate_unhush(&f.gate, "Bluetooth");
    EXPECT_STREQ(fake_calls(), "");
    EXPECT_FALSE(resource_gate_running(&f.gate));
}

TEST(require_fails_while_hushed_naming_who_hushed_it)
{
    gated_fake f;
    f.runner.resource.name = "Wi-Fi";
    resource_gate_want(&f.gate, &f.error);
    resource_gate_hush(&f.gate, "Bluetooth", &f.error);
    EXPECT_FALSE(resource_gate_require(&f.gate, &f.error));
    EXPECT_STREQ(f.error.message, "Wi-Fi is paused while Bluetooth is on.");
    EXPECT_EQ(f.gate.required, 0);
    EXPECT_FALSE(resource_gate_running(&f.gate));
}

TEST(hush_is_refused_while_required)
{
    gated_fake f;
    f.runner.resource.name = "Wi-Fi";
    resource_gate_require(&f.gate, &f.error);
    EXPECT_FALSE(resource_gate_hush(&f.gate, "Bluetooth", &f.error));
    EXPECT_STREQ(f.error.message, "Wi-Fi is in use; it can't pause for Bluetooth.");
    EXPECT_TRUE(resource_gate_running(&f.gate));
    EXPECT_EQ(resource_gate_hushes(&f.gate), 0);
    resource_gate_unhush(&f.gate, "Bluetooth");          /* the refused hush holds nothing */
    EXPECT_STREQ(fake_calls(), "+Wi-Fi");
}

TEST(nested_hushes_by_different_holders)
{
    gated_fake f;
    resource_gate_want(&f.gate, &f.error);
    resource_gate_hush(&f.gate, "Bluetooth", &f.error);
    resource_gate_hush(&f.gate, "NFC", &f.error);
    EXPECT_EQ(resource_gate_hushes(&f.gate), 2);
    resource_gate_unhush(&f.gate, "Bluetooth");
    EXPECT_FALSE(resource_gate_running(&f.gate));
    EXPECT_STREQ(resource_gate_hushed_by(&f.gate), "NFC");   /* never a holder that left */
    resource_gate_unhush(&f.gate, "NFC");
    EXPECT_STREQ(fake_calls(), "+R -R +R");
}

TEST(nested_hushes_in_one_name)
{
    gated_fake f;
    resource_gate_want(&f.gate, &f.error);
    resource_gate_hush(&f.gate, "Bluetooth", &f.error);
    resource_gate_hush(&f.gate, "Bluetooth", &f.error);
    resource_gate_unhush(&f.gate, "Bluetooth");
    EXPECT_FALSE(resource_gate_running(&f.gate));
    resource_gate_unhush(&f.gate, "Bluetooth");
    EXPECT_TRUE(resource_gate_running(&f.gate));
    resource_gate_unhush(&f.gate, "Bluetooth");          /* one too many: nothing happens */
    EXPECT_STREQ(fake_calls(), "+R -R +R");
}

TEST(unhush_in_a_name_that_holds_no_hush_does_nothing)
{
    gated_fake f;
    resource_gate_want(&f.gate, &f.error);
    resource_gate_hush(&f.gate, "Bluetooth", &f.error);
    resource_gate_unhush(&f.gate, "NFC");
    resource_gate_unhush(&f.gate, nullptr);
    EXPECT_FALSE(resource_gate_running(&f.gate));
    EXPECT_STREQ(resource_gate_hushed_by(&f.gate), "Bluetooth");
}

TEST(hushes_are_bounded)
{
    gated_fake f;
    for (int i = 0; i < RESOURCE_GATE_HUSHERS; i++) EXPECT_TRUE(resource_gate_hush(&f.gate, "Bluetooth", &f.error));
    EXPECT_FALSE(resource_gate_hush(&f.gate, "NFC", &f.error));
    EXPECT_STREQ(f.error.message, "R is paused too many times.");
    EXPECT_EQ(resource_gate_hushes(&f.gate), RESOURCE_GATE_HUSHERS);
}

TEST(a_runner_that_cant_come_back_after_unhush_keeps_the_wants_waiting)
{
    gated_fake f;
    f.runner.resource.name = "Wi-Fi";
    resource_gate_want(&f.gate, &f.error);
    resource_gate_hush(&f.gate, "Bluetooth", &f.error);
    f.runner.refuse = true;
    f.runner.refusal = "Not enough memory for the web server.";
    resource_gate_unhush(&f.gate, "Bluetooth");
    EXPECT_FALSE(resource_gate_running(&f.gate));
    EXPECT_EQ(f.gate.wanted, 1);
    EXPECT_STREQ(test_platform_log(), "Wi-Fi stayed off after Bluetooth: Not enough memory for the web server.\n");
    f.runner.refuse = false;
    EXPECT_TRUE(resource_gate_want(&f.gate, &f.error));     /* a new want does not wait for the retry */
    EXPECT_STREQ(fake_calls(), "+Wi-Fi -Wi-Fi !Wi-Fi +Wi-Fi");
    EXPECT_STREQ(test_platform_log(), "Wi-Fi stayed off after Bluetooth: Not enough memory for the web server.\n"
                                      "Wi-Fi is back.\n");
    EXPECT_EQ(f.gate.wanted, 2);
}

TEST(a_refused_hush_fails_the_chain_that_holds_it)
{
    gated_fake f;
    f.runner.resource.name = "Wi-Fi";
    fake_resource_t stack;
    fake_init(&stack, "Stack");
    const app_resource_t hushed = { "Bluetooth", resource_gate_hush_acquire, resource_gate_hush_release, &f.gate };
    const app_resource_t *bluetooth[] = { &hushed, &stack.resource, nullptr };
    resource_gate_require(&f.gate, &f.error);            /* a Wi-Fi tool runs */
    fake_calls_clear();
    EXPECT_FALSE(resource_chain_acquire_list(bluetooth, &f.error));
    EXPECT_STREQ(f.error.message, "Wi-Fi is in use; it can't pause for Bluetooth.");
    EXPECT_STREQ(fake_calls(), "");                      /* the stack was never started */
    resource_gate_unrequire(&f.gate);
    EXPECT_TRUE(resource_chain_acquire_list(bluetooth, &f.error));
    resource_chain_release_list(bluetooth);
    EXPECT_STREQ(fake_calls(), "-Wi-Fi +Stack -Stack");
    EXPECT_EQ(resource_gate_hushes(&f.gate), 0);
}

#endif /* LIFECYCLE_HOST_TEST */
