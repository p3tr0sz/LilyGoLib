#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_announced_pause.cpp
 * @brief Host tests for announced_pause: the order question, message, end of the work, hush; and what a refusal at each
 *        of them leaves behind.
 */
#include "host_test.h"
#include "lifecycle_test_gate_fixture.h"

#include "../lifecycle/announced_pause.h"

#include <string>

namespace {

std::string s_told;             /* "Bluetooth after +R +Q": who, and what had happened by then */

void tell(const char *holder)
{
    s_told += std::string(holder) + " after " + fake_calls();
}

/* The pause has to outlive its tests, so the fakes do too. */
fake_resource_t s_runner, s_question, s_work;
resource_gate_t s_gate = RESOURCE_GATE_INIT(&s_runner.resource);
constexpr AnnouncedPause s_pause(&s_gate, "Bluetooth", &s_question.resource, tell, &s_work.resource);
const app_resource_t s_paused = s_pause.as_resource("Radio paused");

struct Pausing {
    Pausing()
    {
        fake_init(&s_runner, "R");
        fake_init(&s_question, "Q");
        fake_init(&s_work, "W");
        s_gate = RESOURCE_GATE_INIT(&s_runner.resource);
        fake_calls_clear();
        test_platform_clear_log();
        s_told.clear();
    }

    bool pause() { return s_paused.acquire(&s_paused, &error); }
    void go_on() { s_paused.release(&s_paused); }

    resource_error_t error = {};
};

}  // namespace

TEST(announced_pause_asks_tells_ends_the_work_and_stops)
{
    Pausing p;
    resource_gate_want(&s_gate, &p.error);
    EXPECT_TRUE(p.pause());
    EXPECT_STREQ(fake_calls(), "+R +Q +W -R");
    EXPECT_STREQ(s_told.c_str(), "Bluetooth after +R +Q");          /* while it still runs, and before the work ends */
    EXPECT_STREQ(resource_gate_hushed_by(&s_gate), "Bluetooth");
    p.go_on();
    EXPECT_STREQ(fake_calls(), "+R +Q +W -R +R -W -Q");
    EXPECT_EQ(resource_gate_hushes(&s_gate), 0);
}

TEST(announced_pause_that_may_not_be_tells_nobody)
{
    Pausing p;
    resource_gate_want(&s_gate, &p.error);
    s_question.refuse = true;
    s_question.refusal = "Stop Wi-Fi Sniffer first.";
    EXPECT_FALSE(p.pause());
    EXPECT_STREQ(p.error.message, "Stop Wi-Fi Sniffer first.");
    EXPECT_STREQ(fake_calls(), "+R !Q");
    EXPECT_STREQ(s_told.c_str(), "");
    EXPECT_TRUE(resource_gate_running(&s_gate));
}

TEST(announced_pause_with_work_that_does_not_end_changes_nothing)
{
    Pausing p;
    resource_gate_want(&s_gate, &p.error);
    s_work.refuse = true;
    EXPECT_FALSE(p.pause());
    EXPECT_STREQ(fake_calls(), "+R +Q !W -Q");
    EXPECT_TRUE(resource_gate_running(&s_gate));
    EXPECT_EQ(resource_gate_hushes(&s_gate), 0);
}

TEST(announced_pause_of_what_somebody_requires_lets_the_work_go_on)
{
    Pausing p;
    resource_gate_require(&s_gate, &p.error);
    EXPECT_FALSE(p.pause());
    EXPECT_STREQ(fake_calls(), "+R +Q +W -W -Q");
    EXPECT_TRUE(resource_gate_running(&s_gate));
}

TEST(announced_pause_of_what_is_off_tells_nobody_and_keeps_it_off)
{
    Pausing p;
    EXPECT_TRUE(p.pause());
    EXPECT_STREQ(s_told.c_str(), "");
    EXPECT_TRUE(resource_gate_want(&s_gate, &p.error));             /* switched on meanwhile: waits */
    EXPECT_FALSE(resource_gate_running(&s_gate));
    p.go_on();
    EXPECT_TRUE(resource_gate_running(&s_gate));
}

#endif /* LIFECYCLE_HOST_TEST */
