/**
 * @file  crash_files.h
 * @brief The files of crash_log.h, with their limits.
 */
#pragma once

#include "crash_dump.h"

#include <string>
#include <vector>

class CrashFiles {
public:
    static constexpr size_t KEPT_DUMPS = 3;
    static constexpr size_t MOST_LOG_BYTES = 32 * 1024;

    explicit CrashFiles(const std::vector<std::string> &roots);

    /* The name of the file, the same in all folders. "": it is in none of them. */
    std::string keep(const CrashDump &dump) const;

    /* In at least one of the folders. */
    bool add_to_log(const std::string &text) const;

private:
    std::vector<std::string> folders_;
};
