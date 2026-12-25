/**
 * @file  rotating_log.h
 * @brief A text log bounded in size: two files in turn. When a text does not fit the current file, that file
 *        takes the place of the previous one and a new one begins, so the newest lines are always there.
 *
 * Every text is written and closed at once: the reason to keep these lines is a watch that restarts.
 */
#pragma once

#include <cstddef>
#include <string>

class RotatingLog {
public:
    /* <base>.log is the current file, <base>-previous.log the one before. The folder must exist. */
    RotatingLog(const std::string &base, size_t max_file_bytes);

    /* Adds `text`, one line or several, and a newline. false: not written, or not all of it (no room on the disk,
     * no folder, or a text longer than a whole file). Throws nothing. */
    bool append(const std::string &text);

private:
    std::string current_;
    std::string previous_;
    size_t max_file_bytes_;
};
