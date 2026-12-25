/**
 * @file  temporary_folder.h
 * @brief A folder for one test, gone with everything in it when the test ends.
 */
#pragma once

#include <cstdio>
#include <cstdlib>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

class TemporaryFolder {
public:
    TemporaryFolder()
    {
        const char *const base = getenv("TMPDIR");
        std::string name = std::string(base ? base : "/tmp") + "/memory_test.XXXXXX";
        path_ = mkdtemp(&name[0]) ? name : "";
    }
    ~TemporaryFolder()
    {
        for (const std::string &file : files_) remove(file.c_str());
        rmdir(path_.c_str());
    }
    TemporaryFolder(const TemporaryFolder &) = delete;
    TemporaryFolder &operator=(const TemporaryFolder &) = delete;

    /* A path in the folder; the file is removed with it. */
    std::string file(const std::string &name)
    {
        files_.push_back(path_ + "/" + name);
        return files_.back();
    }

private:
    std::string path_;
    std::vector<std::string> files_;
};

/* "" for a file that is not there. */
inline std::string contents_of(const std::string &path)
{
    std::string text;
    FILE *const file = fopen(path.c_str(), "rb");
    if (!file) return text;
    for (int c = fgetc(file); c != EOF; c = fgetc(file)) text += (char)c;
    fclose(file);
    return text;
}
