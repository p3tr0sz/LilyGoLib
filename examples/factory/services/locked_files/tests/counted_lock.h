/**
 * @file  counted_lock.h
 * @brief For the tests of LockedFiles: `files` with a lock that counts, and what another thread or the card does meanwhile.
 */
#pragma once

#include "full_card.h"
#include "services/locked_files/locked_files.h"

#include "core/memory/tests/temporary_folder.h"
#include "tools/host_test.h"

#include <functional>
#include <utility>

namespace locked_files_test {

/* What rename() does: new_file_test.cpp */
enum class Renaming { AsHere, AsOnFat, Fails };
inline Renaming s_renaming = Renaming::AsHere;

struct RenamingIs {
    explicit RenamingIs(Renaming renaming) { s_renaming = renaming; }
    ~RenamingIs() { s_renaming = Renaming::AsHere; }
};

/* What stat() has no answer about, as when the card fails: new_file_test.cpp */
inline std::string s_unanswered;

struct NoAnswerAbout {
    explicit NoAnswerAbout(const std::string &path) { s_unanswered = path; }
    ~NoAnswerAbout() { s_unanswered.clear(); }
};

inline int s_held = 0, s_times_taken = 0, s_pauses = 0;
inline std::function<void(int)> s_when_given_back;     /* how often it was taken until then: what another thread does meanwhile */

inline const LockedFiles files([] { if (s_held++ == 0) s_times_taken++; },
                        [] { s_held--; if (s_when_given_back && !s_held) s_when_given_back(s_times_taken); },
                        [] { s_pauses++; EXPECT_EQ(s_held, 0); });

struct WhenGivenBack {
    explicit WhenGivenBack(std::function<void(int)> work) { s_when_given_back = std::move(work); }
    ~WhenGivenBack() { s_when_given_back = nullptr; }
};

inline bool is_there(const std::string &path)
{
    struct stat found;
    return stat(path.c_str(), &found) == 0;
}

inline int times_taken_since(int before)
{
    EXPECT_EQ(s_held, 0);                                       /* given back, whatever came of it */
    return s_times_taken - before;
}

inline std::string text_of(size_t bytes)
{
    std::string text(bytes, ' ');
    for (size_t at = 0; at < bytes; at++) text[at] = char('a' + at % 23);
    return text;
}

}   // namespace locked_files_test
