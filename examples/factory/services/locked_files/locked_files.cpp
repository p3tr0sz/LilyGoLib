#include "locked_files.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <memory>
#include <utility>

#include <dirent.h>

namespace {

/* Also closed when there is no memory for the text. */
class OpenFile {
public:
    OpenFile(const LockedFiles &files, const std::string &path, const char *mode) : files_(files)
    {
        const LockedFiles::Held held(files_);
        file_ = fopen(path.c_str(), mode);
    }
    ~OpenFile() { close(); }
    OpenFile(const OpenFile &) = delete;
    OpenFile &operator=(const OpenFile &) = delete;

    explicit operator bool() const { return file_ != nullptr; }

    size_t read(char *to, size_t bytes)
    {
        const LockedFiles::Held held(files_);
        return fread(to, 1, bytes, file_);
    }

    bool write(const char *from, size_t bytes)
    {
        const LockedFiles::Held held(files_);
        return fwrite(from, 1, bytes, file_) == bytes;
    }

    bool close()
    {
        if (!file_) return true;
        const LockedFiles::Held held(files_);
        return fclose(std::exchange(file_, nullptr)) == 0;
    }

private:
    const LockedFiles &files_;
    FILE *file_ = nullptr;
};

}   // namespace

bool LockedFiles::read(const std::string &path, std::string &text, size_t max) const
{
    text.clear();
    OpenFile file(*this, path, "rb");
    if (!file) return false;
    for (size_t had = 0, got = 1; got > 0 && had < max; had += got) {
        const size_t want = std::min(max - had, BLOCK_BYTES);
        text.resize(had + want);
        got = file.read(&text[had], want);
        text.resize(had + got);
    }
    return true;
}

bool LockedFiles::put(const std::string &path, const char *mode, const std::string &text) const
{
    OpenFile file(*this, path, mode);
    if (!file) return false;
    bool is_written = true;
    for (size_t at = 0; is_written && at < text.size(); at += BLOCK_BYTES) {
        is_written = file.write(&text[at], std::min(text.size() - at, BLOCK_BYTES));
    }
    return file.close() && is_written;
}

bool LockedFiles::write(const std::string &path, const std::string &text) const
{
    return put(path, "wb", text);
}

bool LockedFiles::append(const std::string &path, const std::string &text) const
{
    return put(path, "ab", text);
}

bool LockedFiles::look_at(const std::string &path, struct stat &found) const
{
    const Held held(*this);
    return stat(path.c_str(), &found) == 0;
}

bool LockedFiles::names_in(const std::string &folder, std::vector<std::string> &names) const
{
    names.clear();
    const Held held(*this);
    const std::unique_ptr<DIR, int (*)(DIR *)> open(opendir(folder.c_str()), closedir);     /* closed before the lock is given */
    if (!open) return false;
    while (const struct dirent *entry = readdir(open.get())) {
        if (strcmp(entry->d_name, ".") && strcmp(entry->d_name, "..")) names.push_back(entry->d_name);
    }
    return true;
}

bool LockedFiles::remove(const std::string &path) const
{
    const Held held(*this);
    return ::remove(path.c_str()) == 0;
}

void LockedFiles::make_folder(const std::string &path) const
{
    const Held held(*this);
    mkdir(path.c_str(), 0775);
}
