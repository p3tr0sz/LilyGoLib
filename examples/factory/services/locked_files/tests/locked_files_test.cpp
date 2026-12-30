#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  locked_files_test.cpp
 * @brief Host tests for files that are read and written with the board lock. That each access has it is a text check:
 *        tools/web_card_lock_test.py.
 */
#include "services/locked_files/locked_files.h"

#include "core/memory/tests/temporary_folder.h"
#include "tools/host_test.h"

#include <functional>
#include <mutex>
#include <signal.h>
#include <sys/resource.h>
#include <thread>

namespace {

int s_held = 0, s_times_taken = 0, s_pauses = 0;
std::function<void(int)> s_when_given_back;     /* how often it was taken until then: what another thread does meanwhile */

const LockedFiles files([] { if (s_held++ == 0) s_times_taken++; },
                        [] { s_held--; if (s_when_given_back && !s_held) s_when_given_back(s_times_taken); },
                        [] { s_pauses++; EXPECT_EQ(s_held, 0); });

/* A write past the first `bytes` of a file fails. */
struct FullCard {
    explicit FullCard(rlim_t bytes) : handler(signal(SIGXFSZ, SIG_IGN))
    {
        getrlimit(RLIMIT_FSIZE, &before);
        struct rlimit limit = before;
        limit.rlim_cur = bytes;
        setrlimit(RLIMIT_FSIZE, &limit);
    }
    ~FullCard()
    {
        setrlimit(RLIMIT_FSIZE, &before);
        signal(SIGXFSZ, handler);
    }

    void (*handler)(int);
    struct rlimit before;
};

struct WhenGivenBack {
    explicit WhenGivenBack(std::function<void(int)> work) { s_when_given_back = std::move(work); }
    ~WhenGivenBack() { s_when_given_back = nullptr; }
};

bool is_there(const std::string &path)
{
    struct stat found;
    return stat(path.c_str(), &found) == 0;
}

void put_file(const std::string &path, const std::string &text)
{
    FILE *const file = fopen(path.c_str(), "wb");
    fputs(text.c_str(), file);
    fclose(file);
}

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

TEST(locked_files_keep_the_old_file_when_the_card_is_full)
{
    TemporaryFolder folder;
    const std::string path = folder.file("accounts.tsv"), old = text_of(6000);
    EXPECT_TRUE(files.write(path, old));
    for (const size_t bytes : { size_t(5000), size_t(40000) }) {        /* fails when it is closed, and in a block */
        {
            const FullCard full(4096);
            EXPECT_FALSE(files.write(path, std::string(bytes, 'b')));
        }
        EXPECT_TRUE(contents_of(path) == old);
        EXPECT_FALSE(is_there(path + ".tmp"));
        EXPECT_EQ(s_held, 0);
    }
    {
        LockedFiles::NewFile cut(files, path);
        {
            const FullCard full(4096);
            EXPECT_FALSE(cut.append(text_of(40000)));
        }
        EXPECT_FALSE(cut.append("there is room again"));
        EXPECT_FALSE(cut.finish());
    }
    EXPECT_TRUE(contents_of(path) == old);
    EXPECT_TRUE(files.write(path, "again"));
    EXPECT_TRUE(contents_of(path) == "again");
}

/* A stop of the watch at any of these moments leaves what is on the card then. */
TEST(locked_files_have_the_old_or_the_new_text_whenever_the_lock_is_free)
{
    TemporaryFolder folder;
    const std::string path = folder.file("accounts.tsv"), old = text_of(6000), changed = text_of(40000);
    EXPECT_TRUE(files.write(path, old));
    int moments = 0;
    {
        const WhenGivenBack look([&](int) {
            const std::string now = contents_of(path);
            moments++;
            EXPECT_TRUE(now == (is_there(path + ".tmp") ? old : changed));
        });
        EXPECT_TRUE(files.write(path, changed));
    }
    EXPECT_EQ(moments, 1 + 3 + 1);
}

TEST(locked_files_find_the_new_file_after_a_stop_before_the_renaming)
{
    TemporaryFolder folder;
    const std::string path = folder.file("rules/b.json"), beside = folder.file("rules/b.json.tmp"), outer = folder.file("rules");
    std::string text;
    files.make_folder(outer);
    put_file(beside, "new");
    EXPECT_FALSE(files.is_missing(path));
    EXPECT_TRUE(files.read(path, text, 100) && text == "new");
    EXPECT_EQ(files.saved_in(outer, ".json").size(), 1u);
    EXPECT_TRUE(files.saved_in(outer, ".json")[0].name == "b.json");
    EXPECT_TRUE(files.saved_in(outer, ".scr").empty());

    put_file(path, "old");                      /* a stop before the removal: the new one may be half a file */
    EXPECT_TRUE(files.read(path, text, 100) && text == "old");
    EXPECT_EQ(files.saved_in(outer, ".json").size(), 1u);

    EXPECT_TRUE(files.remove(path));            /* and it does not come back */
    EXPECT_FALSE(files.read(path, text, 100));
    put_file(beside, "new");
    EXPECT_TRUE(files.remove(path));
    EXPECT_TRUE(files.is_missing(path));
    EXPECT_FALSE(files.remove(path));
}

/* The UI thread and the server's, with the same file. */
TEST(locked_files_let_nobody_into_a_file_that_is_being_written)
{
    TemporaryFolder folder;
    const std::string path = folder.file("rules/b.json"), outer = folder.file("rules");
    std::string text;
    files.make_folder(outer);
    {
        LockedFiles::NewFile first(files, path);
        EXPECT_TRUE(first.append("half"));
        EXPECT_FALSE(files.write(path, "other"));
        EXPECT_FALSE(files.read(path, text, 100));
        EXPECT_TRUE(files.saved_in(outer, ".json").empty());
        EXPECT_FALSE(files.remove(path));
        EXPECT_TRUE(first.append(" and half"));
        EXPECT_TRUE(first.finish());
        EXPECT_FALSE(first.finish());
    }
    EXPECT_TRUE(contents_of(path) == "half and half");
    {
        LockedFiles::NewFile given_up(files, path);
        EXPECT_TRUE(given_up.append("x"));
    }
    EXPECT_TRUE(contents_of(path) == "half and half");
    EXPECT_FALSE(is_there(path + ".tmp"));
    EXPECT_TRUE(files.write(path, "next"));
    EXPECT_EQ(s_held, 0);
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
