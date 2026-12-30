#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  locked_files_test.cpp
 * @brief Host tests for files that are read and written with the board lock. That each access has it is a text check:
 *        tools/web_card_lock_test.py.
 */
#include "counted_lock.h"

#include <mutex>
#include <thread>

using namespace locked_files_test;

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
    std::vector<LockedFiles::Entry> entries = { { "from before", 0, false } };
    struct stat found;
    const int before = s_times_taken;
    EXPECT_FALSE(files.read(missing, text, 100));
    EXPECT_FALSE(files.look_at(missing, found));
    EXPECT_FALSE(files.entries_in(missing, entries));
    EXPECT_FALSE(files.remove(missing));
    EXPECT_FALSE(files.write(missing + "/below", "x"));
    EXPECT_FALSE(files.append(missing + "/below", "x"));
    EXPECT_TRUE(files.is_missing(missing));
    EXPECT_TRUE(text.empty() && entries.empty());
    EXPECT_EQ(times_taken_since(before), 7);
}

TEST(locked_files_list_a_folder_without_itself)
{
    TemporaryFolder folder;
    const std::string script = folder.file("scripts/b.scr"), inner = folder.file("scripts/old"), outer = folder.file("scripts");
    std::vector<LockedFiles::Entry> entries;
    struct stat found;
    files.make_folder(outer);
    files.make_folder(inner);
    files.make_folder(inner);
    EXPECT_TRUE(files.write(script, "echo"));
    EXPECT_TRUE(files.entries_in(outer, entries));
    EXPECT_EQ(entries.size(), 2u);
    for (const LockedFiles::Entry &entry : entries) {
        EXPECT_TRUE(entry.is_folder ? entry.name == "old" : entry.name == "b.scr" && entry.bytes == 4);
    }
    EXPECT_TRUE(files.look_at(inner, found) && S_ISDIR(found.st_mode));
    EXPECT_TRUE(files.look_at(script, found) && found.st_size == 4);
    EXPECT_TRUE(files.remove(script));
    EXPECT_TRUE(files.entries_in(outer, entries));
    EXPECT_EQ(entries.size(), 1u);
    EXPECT_EQ(s_held, 0);
}

/* A thread that takes the lock again at once could keep the UI thread out until the end. */
TEST(locked_files_pause_in_a_long_list)
{
    TemporaryFolder folder;
    std::vector<LockedFiles::Entry> entries;
    const std::string outer = folder.file("many");
    files.make_folder(outer);
    for (int i = 0; i < 20; i++) put_file(folder.file("many/" + std::to_string(i)), "x");
    s_pauses = 0;
    EXPECT_TRUE(files.entries_in(outer, entries));
    EXPECT_EQ(entries.size(), 20u);
    EXPECT_EQ(s_pauses, 2);
    folder.file("many");                        /* once more, as it is removed after its files */
}

/* The number of the file is closed after its first block, as an unmount does it. */
TEST(locked_files_do_not_take_a_failed_read_for_a_short_file)
{
    TemporaryFolder folder;
    const std::string path = folder.file("long.txt"), subfolder = folder.file("sub");
    std::string text;
    EXPECT_TRUE(files.write(path, text_of(40000)));
    {
        const int before = s_times_taken;
        const WhenGivenBack unmount([before](int times) {
            struct stat found;
            for (int number = 3; times == before + 2 && number < 64; number++) {
                if (fstat(number, &found) == 0 && S_ISREG(found.st_mode) && found.st_size == 40000) close(number);
            }
        });
        EXPECT_FALSE(files.read(path, text, 100000));
    }
    EXPECT_TRUE(text.empty());
    EXPECT_FALSE(files.is_missing(path));
    files.make_folder(subfolder);
    EXPECT_FALSE(files.read(subfolder, text, 100));
    EXPECT_FALSE(files.is_missing(subfolder));
    chmod(subfolder.c_str(), 0);                /* the card does not say what is in there */
    EXPECT_FALSE(files.read(subfolder + "/x", text, 100));
    EXPECT_FALSE(files.is_missing(subfolder + "/x"));
    chmod(subfolder.c_str(), 0700);
    EXPECT_TRUE(files.is_missing(subfolder + "/x"));
}

TEST(locked_files_read_a_whole_file_or_nothing)
{
    TemporaryFolder folder;
    const std::string path = folder.file("rule.json");
    std::string text;
    EXPECT_TRUE(files.write(path, "12345"));
    EXPECT_TRUE(files.read_whole(path, text, 5) && text == "12345");
    EXPECT_FALSE(files.read_whole(path, text, 4));
    EXPECT_TRUE(text.empty());
}

/* Also run under the thread sanitizer. */
TEST(locked_files_serve_two_threads)
{
    static std::recursive_mutex lock;
    const LockedFiles shared([] { lock.lock(); }, [] { lock.unlock(); }, [] {});
    TemporaryFolder folder;
    const std::string path = folder.file("rules/b.json"), one = text_of(20000), other = text_of(9);
    const std::string left_over = folder.file("rules/c.json.tmp"), outer = folder.file("rules");
    shared.make_folder(outer);
    put_file(left_over, "x");                   /* the list asks whether it is being written */
    EXPECT_TRUE(shared.write(path, one));
    std::thread server([&] {
        for (int i = 0; i < 100; i++) EXPECT_TRUE(shared.write(path, i % 2 ? one : other));
    });
    for (int i = 0; i < 100; i++) {
        const std::vector<LockedFiles::Entry> saved = shared.saved_in(outer, ".json");
        EXPECT_TRUE(saved.size() == 2 && saved[0].name == "b.json");
        std::string text;
        EXPECT_TRUE(shared.read(path, text, 10) && text == (text.size() == 10 ? one.substr(0, 10) : other));
    }
    server.join();
}

#endif
