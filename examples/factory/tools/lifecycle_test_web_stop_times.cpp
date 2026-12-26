#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_web_stop_times.cpp
 * @brief Host tests for the line that says how long stopping the web server took.
 */
#include "host_test.h"

#include "../web_stop_times.h"

#include <cstdio>
#include <thread>

TEST(stop_times_name_every_part_and_the_limits_it_reached)
{
    StopTimes times;
    EXPECT_TRUE(times.text().empty());
    EXPECT_TRUE(times.measure("requests", [] { std::this_thread::sleep_for(std::chrono::milliseconds(20)); return true; }));
    EXPECT_FALSE(times.measure("answer", [] { std::this_thread::sleep_for(std::chrono::milliseconds(30)); return false; }));
    int total = 0, requests = 0, answer = 0, length = 0;
    const std::string text = times.text();
    EXPECT_EQ(std::sscanf(text.c_str(), "%d ms: requests %d, answer %d (limit)%n", &total, &requests, &answer, &length), 3);
    EXPECT_EQ((int)text.size(), length);
    EXPECT_TRUE(requests >= 20 && answer >= 30);
    EXPECT_EQ(total, requests + answer);
}

TEST(stop_times_start_again_after_a_clear)
{
    StopTimes times;
    times.measure("requests", [] { return false; });
    times.clear();
    EXPECT_TRUE(times.text().empty());
    times.measure("queue", [] { return true; });
    EXPECT_EQ(times.text().find("requests"), std::string::npos);
}

#endif /* LIFECYCLE_HOST_TEST */
