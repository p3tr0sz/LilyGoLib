/**
 * @file  real_folder.h
 * @brief An empty folder of this computer in place of a card; it is gone with this.
 */
#pragma once

#include <array>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include <dirent.h>
#include <signal.h>
#include <sys/resource.h>
#include <unistd.h>

class RealFolder {
public:
    RealFolder()
    {
        const char *tmp = getenv("TMPDIR");
        path = std::string(tmp && *tmp ? tmp : "/tmp") + "/card-test-file-XXXXXX";
        if (!mkdtemp(path.data())) abort();
    }
    ~RealFolder()
    {
        for (const std::string &name : names()) ::remove(path_of(name).c_str());
        rmdir(path.c_str());
    }
    RealFolder(const RealFolder &) = delete;
    RealFolder &operator=(const RealFolder &) = delete;

    std::string path_of(const std::string &name) const { return path + "/" + name; }

    std::vector<std::string> names() const
    {
        std::vector<std::string> all;
        DIR *folder = opendir(path.c_str());
        while (const dirent *one = readdir(folder)) {
            if (one->d_name[0] != '.') all.push_back(one->d_name);
        }
        closedir(folder);
        return all;
    }

    void put(const std::string &name, const std::string &text) const
    {
        FILE *file = fopen(path_of(name).c_str(), "wb");
        fwrite(text.data(), 1, text.size(), file);
        fclose(file);
    }

    std::string text_of(const std::string &name) const
    {
        FILE *file = fopen(path_of(name).c_str(), "rb");
        if (!file) return "(no such file)";
        std::string text;
        std::array<char, 4096> piece;
        for (size_t got; (got = fread(piece.data(), 1, piece.size(), file)) > 0;) text.append(piece.data(), got);
        fclose(file);
        return text;
    }

    std::string path;
};

/* The number that the next file will get which is opened: the same one as before if nobody left one open. */
inline int next_file_number()
{
    const int number = dup(0);
    close(number);
    return number;
}

/* As on a card of the watch, which has 5 files open at most. */
class FewFiles {
public:
    explicit FewFiles(rlim_t more)
    {
        getrlimit(RLIMIT_NOFILE, &before_);
        const struct rlimit few = { next_file_number() + more, before_.rlim_max };
        setrlimit(RLIMIT_NOFILE, &few);
    }
    ~FewFiles() { setrlimit(RLIMIT_NOFILE, &before_); }

private:
    struct rlimit before_;
};

/* No file can be longer than this: the block that goes over it is written in part, as on a card that gets full. One that
 * starts there is refused with an error of its own (EFBIG), which no card gives. */
class SmallFiles {
public:
    explicit SmallFiles(rlim_t bytes) : old_action_(signal(SIGXFSZ, SIG_IGN))
    {
        getrlimit(RLIMIT_FSIZE, &before_);
        const struct rlimit small = { bytes, before_.rlim_max };
        setrlimit(RLIMIT_FSIZE, &small);
    }
    ~SmallFiles()
    {
        setrlimit(RLIMIT_FSIZE, &before_);
        signal(SIGXFSZ, old_action_);
    }

private:
    struct rlimit before_;
    void (*const old_action_)(int);
};
