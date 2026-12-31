#include "crash_files.h"

#include "core/memory/rotating_log.h"

#include <algorithm>
#include <cstdio>
#include <dirent.h>
#include <memory>
#include <sys/stat.h>

namespace {

struct FileCloser {
    void operator()(FILE *file) const { fclose(file); }
};
struct FolderCloser {
    void operator()(DIR *folder) const { closedir(folder); }
};

std::string dump_name(unsigned number)
{
    char name[32];
    snprintf(name, sizeof(name), "dump-%04u.bin", number);
    return name;
}

/* Smallest first. */
std::vector<unsigned> dumps_in(const std::string &folder)
{
    std::vector<unsigned> numbers;
    const std::unique_ptr<DIR, FolderCloser> opened(opendir(folder.c_str()));
    if (!opened) return numbers;
    while (const dirent *entry = readdir(opened.get())) {
        unsigned number = 0;
        if (sscanf(entry->d_name, "dump-%u.bin", &number) == 1 && dump_name(number) == entry->d_name) numbers.push_back(number);
    }
    std::sort(numbers.begin(), numbers.end());
    return numbers;
}

bool copy(const CrashDump &dump, FILE *file)
{
    uint8_t piece[512];
    for (size_t done = 0; done < dump.size();) {
        const size_t length = std::min(sizeof(piece), dump.size() - done);
        if (!dump.read(done, piece, length) || fwrite(piece, 1, length, file) != length) return false;
        done += length;
    }
    return true;
}

bool write(const CrashDump &dump, const std::string &path)
{
    std::unique_ptr<FILE, FileCloser> file(fopen(path.c_str(), "wb"));
    if (!file) return false;
    const bool is_copied = copy(dump, file.get());
    const bool is_written = fclose(file.release()) == 0 && is_copied;      /* a full disk may only show when closing */
    if (!is_written) remove(path.c_str());
    return is_written;
}

/* Before the new one is written, so that there is room for it. */
void make_room_in(const std::string &folder)
{
    const std::vector<unsigned> numbers = dumps_in(folder);
    for (size_t i = 0; i + CrashFiles::KEPT_DUMPS <= numbers.size(); i++) remove((folder + "/" + dump_name(numbers[i])).c_str());
}

}   // namespace

CrashFiles::CrashFiles(const std::vector<std::string> &roots)
{
    for (const std::string &root : roots) {
        folders_.push_back(root + "/crashes");
        mkdir(folders_.back().c_str(), 0775);
    }
}

std::string CrashFiles::keep(const CrashDump &dump) const
{
    if (dump.size() == 0) return "";
    unsigned number = 1;
    for (const std::string &folder : folders_) {
        const std::vector<unsigned> numbers = dumps_in(folder);
        if (!numbers.empty()) number = std::max(number, numbers.back() + 1);
    }
    const std::string name = dump_name(number);
    bool is_kept = false;
    for (const std::string &folder : folders_) {
        make_room_in(folder);
        is_kept = write(dump, folder + "/" + name) || is_kept;
    }
    return is_kept ? name : "";
}

bool CrashFiles::add_to_log(const std::string &text) const
{
    bool is_added = false;
    for (const std::string &folder : folders_) {
        is_added = RotatingLog(folder + "/crashes", MOST_LOG_BYTES / 2).append(text) || is_added;
    }
    return is_added;
}
