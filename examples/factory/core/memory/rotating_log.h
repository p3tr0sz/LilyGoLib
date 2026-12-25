/**
 * @file  rotating_log.h
 * @brief A text log bounded in size: two files in turn. When a line does not fit the current file, that file
 *        takes the place of the previous one and a new one begins, so the newest lines are always there.
 *
 * Every line is written and closed at once: the reason to keep these lines is a watch that restarts.
 */
#pragma once

#include <cstddef>
#include <string>

class RotatingLog {
public:
    /* <base>.log is the current file, <base>-previous.log the one before. The folder must exist. */
    RotatingLog(const std::string &base, size_t max_file_bytes);

    /* Adds `line` and a newline. false: not written (no room on the disk, no folder, or a line longer than a
     * whole file). */
    bool append(const std::string &line);

private:
    std::string current_;
    std::string previous_;
    size_t max_file_bytes_;
};
