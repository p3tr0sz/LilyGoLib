#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_web_control_port.cpp
 * @brief Host tests for the port of the web server's messages, which is another one at every start.
 */
#include "host_test.h"

#include "../web_control_port.h"

#include <set>

TEST(control_port_is_another_one_at_every_start_and_stays_in_its_range)
{
    std::set<uint16_t> used;
    uint16_t before = 0;
    for (int start = 0; start < 5 * CONTROL_PORTS; start++) {
        const uint16_t port = next_control_port();
        EXPECT_TRUE(port != before);
        EXPECT_TRUE(port >= FIRST_CONTROL_PORT && port < FIRST_CONTROL_PORT + CONTROL_PORTS);
        used.insert(port);
        before = port;
    }
    EXPECT_EQ((int)used.size(), CONTROL_PORTS);
}

TEST(server_that_starts_at_once_takes_one_control_port)
{
    int starts = 0;
    start_on_a_control_port([&](uint16_t) { starts++; return false; });
    EXPECT_EQ(starts, 1);
}

TEST(server_whose_control_port_is_taken_starts_at_the_next_one)
{
    std::set<uint16_t> tried;
    start_on_a_control_port([&](uint16_t port) { tried.insert(port); return tried.size() < 2; });
    EXPECT_EQ((int)tried.size(), 2);
}

TEST(server_that_finds_every_control_port_taken_gives_up)
{
    std::set<uint16_t> tried;
    start_on_a_control_port([&](uint16_t port) { tried.insert(port); return true; });
    EXPECT_EQ((int)tried.size(), CONTROL_PORT_TRIES);
}

#endif /* LIFECYCLE_HOST_TEST */
