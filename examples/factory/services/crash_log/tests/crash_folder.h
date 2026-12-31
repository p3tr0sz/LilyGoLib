/**
 * @file  crash_folder.h
 * @brief A root for the folder crashes/, gone when the test ends.
 */
#pragma once

#include "core/memory/tests/temporary_folder.h"

#include <dirent.h>
#include <set>

class CrashFolder {
public:
    CrashFolder() : root(parent_.file("root"))
    {
        mkdir(root.c_str(), 0775);
    }
    ~CrashFolder()
    {
        for (const std::string &name : files()) remove((root + "/crashes/" + name).c_str());
        rmdir((root + "/crashes").c_str());
    }
    CrashFolder(const CrashFolder &) = delete;
    CrashFolder &operator=(const CrashFolder &) = delete;

    std::set<std::string> files() const
    {
        std::set<std::string> names;
        DIR *const folder = opendir((root + "/crashes").c_str());
        if (!folder) return names;
        while (const dirent *entry = readdir(folder)) {
            if (entry->d_name[0] != '.') names.insert(entry->d_name);
        }
        closedir(folder);
        return names;
    }

    std::string text(const std::string &name) const { return contents_of(root + "/crashes/" + name); }

private:
    TemporaryFolder parent_;        /* before root, which is in it */

public:
    const std::string root;
};
