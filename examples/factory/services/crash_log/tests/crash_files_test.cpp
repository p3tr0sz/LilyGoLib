#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  crash_files_test.cpp
 * @brief Host tests for CrashFiles: which files there are, and that they stay within their limits.
 */
#include "tools/host_test.h"

#include "crash_folder.h"
#include "fake_dump.h"
#include "services/crash_log/crash_files.h"

TEST(crash_files_keep_a_dump_as_it_is_in_each_folder)
{
    const CrashFolder flash, card;
    const std::string bytes(1300, 'd');         /* more than one piece, and not a whole number of them */
    EXPECT_EQ(CrashFiles({ flash.root, card.root }).keep(FakeDump(bytes)), "dump-0001.bin");
    EXPECT_EQ(flash.text("dump-0001.bin"), bytes);
    EXPECT_EQ(card.text("dump-0001.bin"), bytes);
}

TEST(crash_files_keep_the_last_three_dumps)
{
    const CrashFolder flash;
    for (int i = 0; i < 5; i++) CrashFiles({ flash.root }).keep(FakeDump("dump"));
    EXPECT_TRUE(flash.files() == (std::set<std::string>{ "dump-0003.bin", "dump-0004.bin", "dump-0005.bin" }));
}

TEST(crash_files_give_a_dump_one_name_in_folders_that_differ)
{
    const CrashFolder flash, card;
    CrashFiles({ flash.root }).keep(FakeDump("one"));
    EXPECT_EQ(CrashFiles({ card.root, flash.root }).keep(FakeDump("two")), "dump-0002.bin");
    EXPECT_EQ(card.text("dump-0002.bin"), "two");
}

TEST(crash_files_leave_nothing_of_a_dump_that_cannot_be_read)
{
    const CrashFolder flash;
    FakeDump dump("dump");
    dump.is_unreadable = true;
    EXPECT_EQ(CrashFiles({ flash.root }).keep(dump), "");
    EXPECT_TRUE(flash.files().empty());
}

TEST(crash_files_log_stays_below_its_limit_and_has_the_newest)
{
    const CrashFolder flash;
    const CrashFiles files({ flash.root });
    for (int i = 0; i < 100; i++) EXPECT_TRUE(files.add_to_log(std::string(1000, 'c') + std::to_string(i)));
    const std::string log = flash.text("crashes.log");
    EXPECT_TRUE(log.size() + flash.text("crashes-previous.log").size() <= CrashFiles::MOST_LOG_BYTES);
    EXPECT_TRUE(log.find("c99\n") != std::string::npos);
}

TEST(crash_files_without_any_folder_say_so)
{
    EXPECT_EQ(CrashFiles({}).keep(FakeDump("dump")), "");
    EXPECT_FALSE(CrashFiles({ "/there/is/none" }).add_to_log("text"));
}

#endif /* LIFECYCLE_HOST_TEST */
