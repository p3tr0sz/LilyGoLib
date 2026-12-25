/**
 * @file  rotating_log.cpp
 * @brief A text log in two files in turn (rotating_log.h).
 */
#include "rotating_log.h"

#include <cstdio>
#include <memory>

namespace {

struct FileCloser {
    void operator()(FILE *file) const { fclose(file); }
};
using File = std::unique_ptr<FILE, FileCloser>;

struct FileEnd {
    size_t size;               /* 0 for a file that is not there */
    bool inside_a_line;        /* the last write was cut off: power, a full disk */
};

FileEnd end_of(const std::string &path)
{
    const File file(fopen(path.c_str(), "rb"));
    if (!file || fseek(file.get(), -1, SEEK_END) != 0) return { 0, false };
    const int last = fgetc(file.get());
    const long size = ftell(file.get());
    return { size > 0 ? (size_t)size : 0, last != '\n' };
}

}  // namespace

RotatingLog::RotatingLog(const std::string &base, size_t max_file_bytes)
    : current_(base + ".log"), previous_(base + "-previous.log"), max_file_bytes_(max_file_bytes)
{
}

bool RotatingLog::append(std::string text)
{
    text += '\n';
    if (text.size() > max_file_bytes_) return false;
    const FileEnd end = end_of(current_);
    std::string gap = end.inside_a_line ? "\n" : "";
    if (end.size + gap.size() + text.size() > max_file_bytes_) {
        remove(previous_.c_str());          /* FAT cannot rename over an existing file */
        if (rename(current_.c_str(), previous_.c_str()) != 0) return false;     /* or it would grow for good */
        gap.clear();
    }
    File file(fopen(current_.c_str(), "ab"));
    if (!file) return false;
    const bool written = fputs(gap.c_str(), file.get()) >= 0 &&
                         fwrite(text.data(), 1, text.size(), file.get()) == text.size();
    return fclose(file.release()) == 0 && written;     /* a full disk may only show when closing */
}
