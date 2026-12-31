#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  crash_report_test.cpp
 * @brief Host tests for crash_report(): the text when little is known, or much. saved_crash_test.cpp has a whole one.
 */
#include "tools/host_test.h"

#include "services/crash_log/crash_report.h"

TEST(crash_report_leaves_out_what_is_not_known)
{
    EXPECT_EQ(crash_report({ true, "BROWNOUT", "", "?", {} }, {}, std::nullopt, ""),
              "== found at the start of ?\nrestart: BROWNOUT, app: none\ndump: none\n");
}

TEST(crash_report_names_the_open_app)
{
    const std::string text = crash_report({ true, "PANIC", "Mesh", "?", {} }, {}, std::nullopt, "");
    EXPECT_TRUE(text.find("app: Mesh\n") != std::string::npos);
}

TEST(crash_report_counts_back_also_when_the_clock_began_anew_meanwhile)
{
    const FormerTrail trail{ { { 0xfffffff0u, "before" }, { 0x10, "after" } }, "", {} };
    const std::string text = crash_report({ true, "PANIC", "", "?", {} }, trail, std::nullopt, "");
    EXPECT_TRUE(text.find("         -32  before\n           0  after\n") != std::string::npos);
}

#endif /* LIFECYCLE_HOST_TEST */
