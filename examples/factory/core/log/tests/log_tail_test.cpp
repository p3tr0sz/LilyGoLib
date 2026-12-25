#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  log_tail_test.cpp
 * @brief Host tests for append_log_tail(): the text of the Terminal's `logs` command.
 */
#include "tools/host_test.h"

#include "core/log/log_tail.h"
#include "test_ring.h"

TEST(log_tail_shows_the_last_lines_oldest_first)
{
    TestRing log(100);
    for (const char *text : { "one", "", "three" }) log.add(text);
    std::string out = "before\n";
    append_log_tail(log.ring, 2, out);
    EXPECT_EQ(out, "before\n\nthree\n");
    out.clear();
    append_log_tail(log.ring, 200, out);
    EXPECT_EQ(out, "one\n\nthree\n");
}

TEST(log_tail_says_when_there_are_no_lines_yet)
{
    TestRing log(100);
    std::string out;
    append_log_tail(log.ring, 20, out);
    EXPECT_EQ(out, "(no log lines yet)\n");
}

TEST(log_tail_says_when_there_is_no_memory_for_the_log)
{
    LineRing ring(test_clock);
    EXPECT_FALSE(ring.begin(nullptr, LineRing::block_bytes(100)));
    ring.add("lost", 4);
    std::string out;
    append_log_tail(ring, 20, out);
    EXPECT_EQ(out, "(no memory for the log)\n");
}

#endif /* LIFECYCLE_HOST_TEST */
