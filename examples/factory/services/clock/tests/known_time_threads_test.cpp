#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  known_time_threads_test.cpp
 * @brief Host test for the one thing another task may do: say that the clock was set, while the shell asks what rings.
 */
#include "tools/host_test.h"

#include "fake_clock_parts.h"

#include <thread>

TEST(clock_set_by_another_task_is_noticed_while_the_shell_asks)
{
    WatchWithAClock watch;
    watch.alarms().write(0, once(7, 30));
    watch.rings_within(1000);
    const int before = watch.rtc.readings;
    std::thread network([&watch] {
        for (int i = 0; i < 1000; i++) watch.clock->time.look_again_soon();
    });
    for (int i = 0; i < 1000; i++) EXPECT_FALSE(watch.rings());
    network.join();
    watch.rings();
    EXPECT_TRUE(watch.rtc.readings > before);
    EXPECT_FALSE(watch.rings());
}
#endif /* LIFECYCLE_HOST_TEST */
