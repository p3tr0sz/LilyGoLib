#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  new_file_test.cpp
 * @brief Host tests for replacing a file: whatever fails, and whenever the watch stops, the old or the new one is there.
 */
#include "counted_lock.h"

#include <cerrno>
#include <fcntl.h>

using namespace locked_files_test;

/* In place of the one of the C library, which replaces a file that has the new name. */
extern "C" int rename(const char *from, const char *to)
{
    if (s_renaming == Renaming::Fails) return errno = EIO, -1;
    if (s_renaming == Renaming::AsOnFat && access(to, F_OK) == 0) return errno = EEXIST, -1;
    return renameat(AT_FDCWD, from, AT_FDCWD, to);
}

extern "C" int stat(const char *path, struct stat *found)
{
    if (s_unanswered == path) return errno = EIO, -1;
    return fstatat(AT_FDCWD, path, found, 0);
}

TEST(locked_files_replace_a_file_on_fat)
{
    TemporaryFolder folder;
    const RenamingIs fat(Renaming::AsOnFat);
    const std::string path = folder.file("rule.json");
    EXPECT_TRUE(files.write(path, "old"));
    EXPECT_TRUE(files.write(path, "new"));
    EXPECT_TRUE(contents_of(path) == "new");
}

/* The .tmp is the only copy then: neither the failure nor the next save may cost it. */
TEST(locked_files_keep_the_only_copy_when_the_renaming_fails)
{
    TemporaryFolder folder;
    const std::string path = folder.file("accounts.tsv"), beside = folder.file("accounts.tsv.tmp");
    std::string text;
    EXPECT_TRUE(files.write(path, "old"));
    {
        const RenamingIs broken(Renaming::Fails);
        EXPECT_FALSE(files.write(path, "new"));
        EXPECT_TRUE(files.read(path, text, 100) && text == "new");
        EXPECT_FALSE(files.write(path, "newer"));
        EXPECT_TRUE(files.read(path, text, 100) && text == "new");
    }
    const RenamingIs fat(Renaming::AsOnFat);
    {
        const FullCard full(4096);
        EXPECT_FALSE(files.write(path, text_of(5000)));
    }
    EXPECT_TRUE(files.read(path, text, 100) && text == "new");
    EXPECT_TRUE(contents_of(path) == "new");
    EXPECT_FALSE(is_there(beside));

    remove(path.c_str());
    put_file(beside, "from a stop");
    {
        LockedFiles::NewFile given_up(files, path);
        EXPECT_TRUE(given_up.append("x"));
    }
    EXPECT_TRUE(contents_of(path) == "from a stop");
    EXPECT_EQ(s_held, 0);
}

/* Then it may be the only copy, or a folder. */
TEST(locked_files_write_nothing_when_the_card_does_not_say_what_is_there)
{
    TemporaryFolder folder;
    const std::string path = folder.file("accounts.tsv"), beside = folder.file("accounts.tsv.tmp");
    put_file(beside, "the only copy");
    {
        const NoAnswerAbout tmp(beside);
        EXPECT_FALSE(files.write(path, "new"));
        EXPECT_FALSE(files.is_missing(path));
    }
    EXPECT_TRUE(contents_of(beside) == "the only copy");
    EXPECT_FALSE(is_there(path));

    remove(beside.c_str());
    put_file(path, "old");
    {
        const NoAnswerAbout file(path);
        EXPECT_FALSE(files.write(path, "new"));
        EXPECT_FALSE(files.is_missing(path));
    }
    EXPECT_TRUE(contents_of(path) == "old");
    EXPECT_TRUE(files.write(path, "new"));
    EXPECT_EQ(s_held, 0);
}

TEST(locked_files_do_not_replace_an_empty_folder)
{
    TemporaryFolder folder;
    const std::string path = folder.file("empty");
    files.make_folder(path);
    EXPECT_FALSE(files.write(path, "x"));
    struct stat found;
    EXPECT_TRUE(files.look_at(path, found) && S_ISDIR(found.st_mode));
    EXPECT_FALSE(is_there(path + ".tmp"));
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

    chmod(path.c_str(), 0);                     /* it is there, whatever the card says about it */
    EXPECT_FALSE(files.read(path, text, 100));
    chmod(path.c_str(), 0600);

    EXPECT_TRUE(files.remove(path));            /* and it does not come back */
    EXPECT_FALSE(files.read(path, text, 100));
    put_file(beside, "new");
    EXPECT_TRUE(files.remove(path));
    EXPECT_TRUE(files.is_missing(path));
    EXPECT_FALSE(files.remove(path));

    put_file(beside, "");                       /* a stop while a new one was written, as FAT leaves it */
    EXPECT_TRUE(files.is_missing(path));
    EXPECT_FALSE(files.read(path, text, 100));
    EXPECT_TRUE(files.saved_in(outer, ".json").empty());
    EXPECT_TRUE(files.write(path, "next"));
    EXPECT_TRUE(files.read(path, text, 100) && text == "next");
}

/* The UI thread and the server's, with the same file. */
TEST(locked_files_let_nobody_into_a_file_that_is_being_written)
{
    TemporaryFolder folder;
    const std::string path = folder.file("rules/b.json"), outer = folder.file("rules");
    const std::string half = text_of(40000);    /* more than the C library keeps in memory */
    std::string text;
    files.make_folder(outer);
    {
        LockedFiles::NewFile first(files, path);
        EXPECT_TRUE(first.append(half));
        EXPECT_TRUE(contents_of(path + ".tmp").size() > 0);
        EXPECT_FALSE(files.write(path, "other"));
        EXPECT_FALSE(files.read(path, text, 100));
        EXPECT_TRUE(files.saved_in(outer, ".json").empty());
        EXPECT_FALSE(files.remove(path));
        EXPECT_TRUE(first.append(half));
        EXPECT_TRUE(first.finish());
        EXPECT_FALSE(first.finish());
    }
    EXPECT_TRUE(contents_of(path) == half + half);
    {
        LockedFiles::NewFile given_up(files, path);
        EXPECT_TRUE(given_up.append("x"));
    }
    EXPECT_TRUE(contents_of(path) == half + half);
    EXPECT_FALSE(is_there(path + ".tmp"));
    EXPECT_TRUE(files.write(path, "next"));
    EXPECT_EQ(s_held, 0);
}

#endif
