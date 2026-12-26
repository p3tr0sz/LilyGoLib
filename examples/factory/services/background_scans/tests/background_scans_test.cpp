#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  background_scans_test.cpp
 * @brief Host tests for the pause of background scans. The test is the UI thread inside its loop, so it holds the board
 *        lock. Also run under the thread sanitizer.
 */
#include "tools/host_test.h"
#include "tools/host_test_gate.h"

#include "services/background_scans/background_scans.h"
#include "services/board/board_lock.h"

#include <chrono>
#include <thread>

namespace {

struct InsideTheLoop {
    InsideTheLoop() { board_lock_take(); }
    ~InsideTheLoop() { board_lock_give(); background_scans_resume(); }
};

/* A scan that takes `rounds` looks at the radio, or 20 s, unless it is told to end. */
struct ScanTask {
    explicit ScanTask(int rounds = 2000) : task([this, rounds] {
        const BackgroundScan scan;
        was_granted = static_cast<bool>(scan);
        started.open();
        for (int i = 0; was_granted && i < rounds && !scan.is_broken_off(); i++) {
            board_lock_take();                      /* for example to write a line into the log on the card */
            board_lock_give();
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        was_broken_off = scan.is_broken_off();
    })
    {
        started.wait();
    }

    void end() { task.join(); }

    bool was_granted = false;
    bool was_broken_off = false;
    Gate started;
    std::thread task;                               /* last: it uses the others */
};

}  // namespace

TEST(pause_ends_a_running_scan_that_needs_the_board_lock)
{
    const InsideTheLoop ui_thread;
    ScanTask scan;
    EXPECT_TRUE(background_scans_pause());
    scan.end();
    EXPECT_TRUE(scan.was_granted);
    EXPECT_TRUE(scan.was_broken_off);
}

TEST(no_scan_starts_while_they_are_paused)
{
    const InsideTheLoop ui_thread;
    EXPECT_FALSE(background_scans_are_paused());
    EXPECT_TRUE(background_scans_pause());
    EXPECT_TRUE(background_scans_are_paused());
    ScanTask refused;
    refused.end();
    EXPECT_FALSE(refused.was_granted);
    background_scans_resume();
    EXPECT_FALSE(background_scans_are_paused());
    ScanTask granted(1);
    board_lock_give();
    granted.end();
    board_lock_take();
    EXPECT_TRUE(granted.was_granted);
    EXPECT_FALSE(granted.was_broken_off);
}

TEST(scan_that_does_not_look_at_the_pause_is_not_paused_and_others_may_start)
{
    const InsideTheLoop ui_thread;
    Gate started, end;
    std::thread deaf([&] {
        const BackgroundScan scan;
        started.open();
        end.wait();
    });
    started.wait();
    EXPECT_FALSE(background_scans_pause());
    EXPECT_FALSE(background_scans_are_paused());
    end.open();
    deaf.join();
    EXPECT_TRUE(background_scans_pause());          /* its late end is not missed */
}

#endif /* LIFECYCLE_HOST_TEST */
