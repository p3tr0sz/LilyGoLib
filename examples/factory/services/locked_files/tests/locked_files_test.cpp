#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  locked_files_test.cpp
 * @brief Host tests for files that are read and written with the board lock. That each access has it is a text check:
 *        tools/web_card_lock_test.py.
 */
#include "services/locked_files/locked_files.h"

#include "core/memory/tests/temporary_folder.h"
#include "tools/host_test.h"

#include <algorithm>

namespace {

int s_held = 0, s_times_taken = 0;

const LockedFiles files([] { s_held++; s_times_taken++; }, [] { s_held--; });

int times_taken_since(int before)
{
    EXPECT_EQ(s_held, 0);                                       /* given back, whatever came of it */
    return s_times_taken - before;
}

std::string text_of(size_t bytes)
{
    std::string text(bytes, ' ');
    for (size_t at = 0; at < bytes; at++) text[at] = char('a' + at % 23);
    return text;
}

}   // namespace

TEST(locked_files_read_back_what_was_written)
{
    TemporaryFolder folder;
    const std::string path = folder.file("rule.json");
    std::string text = "from before";
    EXPECT_TRUE(files.write(path, "{\"on\":1}"));
    EXPECT_TRUE(files.append(path, "\n"));
    EXPECT_TRUE(files.read(path, text, 100));
    EXPECT_TRUE(text == "{\"on\":1}\n");
    EXPECT_TRUE(files.write(path, ""));
    EXPECT_TRUE(files.read(path, text, 100));
    EXPECT_TRUE(text.empty());
    EXPECT_EQ(s_held, 0);
}

TEST(locked_files_read_no_more_than_they_are_asked_for)
{
    TemporaryFolder folder;
    const std::string path = folder.file("long.txt"), all = text_of(3 * LockedFiles::BLOCK_BYTES + 5);
    std::string text;
    EXPECT_TRUE(files.write(path, all));
    for (const size_t max : { size_t(10), LockedFiles::BLOCK_BYTES, LockedFiles::BLOCK_BYTES + 1, all.size() }) {
        EXPECT_TRUE(files.read(path, text, max));
        EXPECT_TRUE(text == all.substr(0, max));
    }
    EXPECT_TRUE(files.read(path, text, 10 * all.size()));
    EXPECT_TRUE(text == all);
}

/* The UI thread stands still for as long as it is held. */
TEST(locked_files_give_the_lock_back_between_the_blocks_of_a_long_file)
{
    TemporaryFolder folder;
    const std::string path = folder.file("long.txt");
    std::string text;
    int before = s_times_taken;
    EXPECT_TRUE(files.write(path, text_of(3 * LockedFiles::BLOCK_BYTES)));
    EXPECT_EQ(times_taken_since(before), 1 + 3 + 1);            /* open, three blocks, close */
    before = s_times_taken;
    EXPECT_TRUE(files.read(path, text, 3 * LockedFiles::BLOCK_BYTES));
    EXPECT_EQ(times_taken_since(before), 1 + 3 + 1);
}

TEST(locked_files_say_that_there_is_nothing_and_give_the_lock_back)
{
    TemporaryFolder folder;
    const std::string missing = folder.file("none");
    std::string text = "from before";
    std::vector<std::string> names = { "from before" };
    struct stat found;
    const int before = s_times_taken;
    EXPECT_FALSE(files.read(missing, text, 100));
    EXPECT_FALSE(files.look_at(missing, found));
    EXPECT_FALSE(files.names_in(missing, names));
    EXPECT_FALSE(files.remove(missing));
    EXPECT_FALSE(files.write(missing + "/below", "x"));
    EXPECT_TRUE(text.empty() && names.empty());
    EXPECT_EQ(times_taken_since(before), 5);
}

TEST(locked_files_list_a_folder_without_itself)
{
    TemporaryFolder folder;
    const std::string script = folder.file("scripts/b.scr"), inner = folder.file("scripts/old"), outer = folder.file("scripts");
    std::vector<std::string> names;
    struct stat found;
    files.make_folder(outer);
    files.make_folder(inner);
    files.make_folder(inner);
    EXPECT_TRUE(files.write(script, "echo"));
    EXPECT_TRUE(files.names_in(outer, names));
    std::sort(names.begin(), names.end());
    EXPECT_TRUE(names == std::vector<std::string>({ "b.scr", "old" }));
    EXPECT_TRUE(files.look_at(inner, found) && S_ISDIR(found.st_mode));
    EXPECT_TRUE(files.look_at(script, found) && found.st_size == 4);
    EXPECT_TRUE(files.remove(script));
    EXPECT_TRUE(files.names_in(outer, names));
    EXPECT_EQ(names.size(), 1u);
    EXPECT_EQ(s_held, 0);
}

#endif
