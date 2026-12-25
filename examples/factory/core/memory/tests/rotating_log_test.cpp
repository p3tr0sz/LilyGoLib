#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  rotating_log_test.cpp
 * @brief Host tests for RotatingLog: bounded size, two files in turn, nowhere to write.
 */
#include "tools/host_test.h"

#include "core/memory/rotating_log.h"
#include "temporary_folder.h"

#include <signal.h>
#include <sys/resource.h>

namespace {

/* No file grows past `bytes` while this lives: writes are cut off there, as on a full disk. */
class FileSizeLimit {
public:
    explicit FileSizeLimit(rlim_t bytes)
    {
        signal(SIGXFSZ, SIG_IGN);
        getrlimit(RLIMIT_FSIZE, &before_);
        const rlimit limit = { bytes, before_.rlim_max };
        setrlimit(RLIMIT_FSIZE, &limit);
    }
    ~FileSizeLimit() { setrlimit(RLIMIT_FSIZE, &before_); }

private:
    rlimit before_;
};

}  // namespace

TEST(log_adds_to_what_an_earlier_run_wrote)
{
    TemporaryFolder folder;
    const std::string current = folder.file("fail.log"), base = current.substr(0, current.size() - 4);
    EXPECT_TRUE(RotatingLog(base, 100).append("before the restart"));
    EXPECT_TRUE(RotatingLog(base, 100).append("after it"));
    EXPECT_TRUE(contents_of(current) == "before the restart\nafter it\n");
}

TEST(log_moves_a_full_file_aside_and_drops_the_one_before)
{
    TemporaryFolder folder;
    const std::string current = folder.file("fail.log"), previous = folder.file("fail-previous.log");
    RotatingLog log(current.substr(0, current.size() - 4), 10);
    EXPECT_TRUE(log.append("1234"));
    EXPECT_TRUE(log.append("5678"));                       /* exactly full */
    EXPECT_TRUE(contents_of(previous).empty());
    EXPECT_TRUE(log.append("abcd"));
    EXPECT_TRUE(contents_of(current) == "abcd\n");
    EXPECT_TRUE(contents_of(previous) == "1234\n5678\n");
    EXPECT_TRUE(log.append("efgh"));
    EXPECT_TRUE(log.append("ijkl"));
    EXPECT_TRUE(contents_of(current) == "ijkl\n");
    EXPECT_TRUE(contents_of(previous) == "abcd\nefgh\n");
}

TEST(log_refuses_a_line_longer_than_a_file_and_keeps_the_rest)
{
    TemporaryFolder folder;
    const std::string current = folder.file("fail.log");
    RotatingLog log(current.substr(0, current.size() - 4), 10);
    EXPECT_TRUE(log.append("1234"));
    EXPECT_FALSE(log.append("0123456789"));
    EXPECT_TRUE(contents_of(current) == "1234\n");
}

TEST(log_says_when_there_is_nowhere_to_write)
{
    EXPECT_FALSE(RotatingLog("/no/such/folder/fail", 100).append("line"));
}

TEST(log_makes_a_missing_file)
{
    TemporaryFolder folder;
    const std::string current = folder.file("fail.log");
    EXPECT_TRUE(RotatingLog(current.substr(0, current.size() - 4), 100).append(""));
    EXPECT_TRUE(contents_of(current) == "\n");
}

TEST(log_says_when_the_file_cannot_be_written)
{
    TemporaryFolder folder;
    const std::string current = folder.file("fail.log");
    RotatingLog log(current.substr(0, current.size() - 4), 100);
    EXPECT_TRUE(log.append("old"));
    chmod(current.c_str(), 0444);
    EXPECT_FALSE(log.append("new"));
    chmod(current.c_str(), 0644);
    EXPECT_TRUE(contents_of(current) == "old\n");
}

TEST(log_keeps_the_full_file_when_it_cannot_be_moved_aside)
{
    TemporaryFolder folder;
    const std::string in_the_way = folder.file("fail-previous.log/file"), current = folder.file("fail.log");
    const std::string previous = folder.file("fail-previous.log");
    mkdir(previous.c_str(), 0775);
    fclose(fopen(in_the_way.c_str(), "w"));
    RotatingLog log(current.substr(0, current.size() - 4), 10);
    EXPECT_TRUE(log.append("12345678"));
    EXPECT_FALSE(log.append("next"));
    EXPECT_TRUE(contents_of(current) == "12345678\n");
}

TEST(log_begins_a_new_line_after_one_that_was_cut_off)
{
    TemporaryFolder folder;
    const std::string current = folder.file("fail.log");
    RotatingLog log(current.substr(0, current.size() - 4), 100);
    {
        const FileSizeLimit full_disk(6);              /* also what a card pulled out half way leaves */
        EXPECT_FALSE(log.append("0123456789"));
    }
    EXPECT_TRUE(contents_of(current) == "012345");
    EXPECT_TRUE(log.append("next"));
    EXPECT_TRUE(contents_of(current) == "012345\nnext\n");
}

TEST(log_begins_a_new_file_without_an_empty_line_when_the_full_one_was_cut_off)
{
    TemporaryFolder folder;
    const std::string current = folder.file("fail.log");
    RotatingLog log(current.substr(0, current.size() - 4), 10);
    {
        const FileSizeLimit full_disk(6);
        EXPECT_FALSE(log.append("12345678"));
    }
    EXPECT_TRUE(log.append("next"));
    EXPECT_TRUE(contents_of(current) == "next\n");
    EXPECT_TRUE(contents_of(folder.file("fail-previous.log")) == "123456");
}

TEST(log_counts_the_newline_after_a_cut_off_line)
{
    TemporaryFolder folder;
    const std::string current = folder.file("fail.log");
    for (const std::string line : { "ab", "abc" }) {
        FILE *const cut_off = fopen(current.c_str(), "w");
        fputs("123456", cut_off);
        fclose(cut_off);
        EXPECT_TRUE(RotatingLog(current.substr(0, current.size() - 4), 10).append(line));
        EXPECT_EQ(contents_of(current), line == "ab" ? "123456\nab\n" : "abc\n");      /* 10 bytes fit, 11 do not */
    }
}

TEST(log_works_again_when_the_card_is_back)
{
    TemporaryFolder folder;
    const std::string card = folder.file("card"), away = folder.file("away"), current = folder.file("card/fail.log");
    mkdir(card.c_str(), 0775);
    RotatingLog log(card + "/fail", 100);
    EXPECT_TRUE(log.append("one"));
    rename(card.c_str(), away.c_str());
    EXPECT_FALSE(log.append("lost"));
    rename(away.c_str(), card.c_str());
    EXPECT_TRUE(log.append("two"));
    EXPECT_TRUE(contents_of(current) == "one\ntwo\n");
    remove(current.c_str());
}

#endif /* LIFECYCLE_HOST_TEST */
