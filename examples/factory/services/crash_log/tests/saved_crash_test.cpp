#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  saved_crash_test.cpp
 * @brief Host tests for save_crash(): what is written after which restart.
 */
#include "tools/host_test.h"

#include "crash_folder.h"
#include "fake_dump.h"
#include "services/crash_log/saved_crash.h"

namespace {

LastRestart crash(const CrashFolder &flash) { return { true, "PANIC", "", "2026-12-31 17:40:00", { flash.root } }; }

}   // namespace

TEST(saved_crash_tells_all_that_is_known)
{
    const CrashFolder flash;
    FakeDump dump("dump");
    const FormerTrail trail{ { { 1000, "woken by the radio" }, { 21005, "UI loop stopped" } }, "display",
                             CrashCircumstances{ 81920, 61440, 63, true } };
    EXPECT_TRUE(save_crash(crash(flash), trail, dump));
    EXPECT_EQ(flash.text("crashes.log"),
              "== found at the start of 2026-12-31 17:40:00\n"
              "restart: PANIC, app: none\n"
              "before: battery 63 %, internal RAM 80 KB free (largest piece 60 KB), Mesh listening\n"
              "last steps, in ms:\n"
              "      -20005  woken by the radio\n"
              "           0  UI loop stopped\n"
              "main loop: display\n"
              "build: 48db4a09b\n"
              "task: loopTask, cause 28, address 0x00000010\n"
              "code: 0x4226e4f6 0x42001234\n"
              "dump: dump-0001.bin\n\n");
    EXPECT_EQ(dump.size(), 0u);
}

TEST(saved_crash_writes_nothing_after_a_usual_restart)
{
    const CrashFolder flash;
    FakeDump dump("");
    LastRestart restart = crash(flash);
    restart.was_crash = false;
    EXPECT_TRUE(save_crash(restart, {}, dump));
    EXPECT_TRUE(flash.files().empty());
}

TEST(saved_crash_without_a_dump_is_still_told)
{
    const CrashFolder flash;
    FakeDump dump("");
    EXPECT_TRUE(save_crash(crash(flash), {}, dump));
    EXPECT_TRUE(flash.text("crashes.log").find("dump: none\n") != std::string::npos);
}

TEST(saved_crash_does_not_take_an_old_dump_for_this_restart)
{
    const CrashFolder flash;
    FakeDump dump("dump");
    LastRestart restart = crash(flash);
    restart.was_crash = false;
    restart.reason = "POWERON";
    EXPECT_TRUE(save_crash(restart, { { { 1, "backlight is on" } }, "", {} }, dump));
    const std::string log = flash.text("crashes.log");
    EXPECT_TRUE(log.find("a dump of an earlier crash") != std::string::npos);
    EXPECT_TRUE(log.find("backlight") == std::string::npos);
}

TEST(saved_crash_keeps_a_dump_that_is_in_no_file_for_the_next_start)
{
    const CrashFolder flash;
    FakeDump dump("dump");
    dump.is_unreadable = true;
    EXPECT_FALSE(save_crash(crash(flash), {}, dump));
    EXPECT_EQ(dump.size(), 4u);
}

TEST(saved_crash_throws_away_a_dump_that_ended_the_start_before)
{
    const CrashFolder flash;
    FakeDump dump("dump");
    FormerTrail trail;
    trail.steps.push_back({ 1, "saving a crash" });
    EXPECT_TRUE(save_crash(crash(flash), trail, dump));
    EXPECT_EQ(dump.size(), 0u);
    EXPECT_TRUE(flash.files() == std::set<std::string>{ "crashes.log" });
}

#endif /* LIFECYCLE_HOST_TEST */
