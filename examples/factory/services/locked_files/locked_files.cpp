#include "locked_files.h"

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <memory>
#include <utility>

#include <dirent.h>

namespace {

std::string unfinished(const std::string &path)
{
    return path + ".tmp";
}

/* With the lock. */
bool is_finished(const std::string &beside)
{
    struct stat found;
    return stat(beside.c_str(), &found) == 0 && found.st_size > 0;
}

/* With the lock. Not the opposite: neither is true when the card does not say. */
bool counts_for_nothing(const std::string &beside)
{
    struct stat found;
    return stat(beside.c_str(), &found) == 0 ? found.st_size == 0 : errno == ENOENT;
}

bool ends_with(const std::string &name, const std::string &ending)
{
    return name.size() > ending.size() && name.compare(name.size() - ending.size(), ending.size(), ending) == 0;
}

/* Closed with the lock, also when there is no memory for the text. */
class OpenFile {
public:
    OpenFile(const LockedFiles &files, FILE *file) : files_(files), file_(file) {}
    ~OpenFile() { close(); }
    OpenFile(const OpenFile &) = delete;
    OpenFile &operator=(const OpenFile &) = delete;

    FILE *get() const { return file_; }

    bool close()
    {
        if (!file_) return true;
        const LockedFiles::Held held(files_);
        return fclose(std::exchange(file_, nullptr)) == 0;
    }

private:
    const LockedFiles &files_;
    FILE *file_;
};

bool write_blocks(const LockedFiles &files, FILE *file, const std::string &text)
{
    for (size_t at = 0; at < text.size(); at += LockedFiles::BLOCK_BYTES) {
        const size_t bytes = std::min(text.size() - at, LockedFiles::BLOCK_BYTES);
        const LockedFiles::Held held(files);
        if (fwrite(&text[at], 1, bytes, file) != bytes) return false;
    }
    return true;
}

}   // namespace

LockedFiles::NewFile::NewFile(const LockedFiles &files, const std::string &path)
    : files_(files), path_(path), beside_(unfinished(path))
{
    const Held held(files_);
    if (files_.is_being_written(path_)) return;
    struct stat found;
    if (stat(path_.c_str(), &found) == 0) {
        if (S_ISDIR(found.st_mode)) return;                     /* finish() would remove an empty one */
    } else if (errno != ENOENT) {
        return;
    } else if (!counts_for_nothing(beside_) && !(is_finished(beside_) && rename(beside_.c_str(), path_.c_str()) == 0)) {
        return;                                                 /* the .tmp may be the only copy: not to be written over */
    }
    files_.being_written_.push_back(path_);
    file_ = fopen(beside_.c_str(), "wb");
    if (!file_) files_.being_written_.pop_back();
    is_whole_ = file_ != nullptr;
}

LockedFiles::NewFile::~NewFile()
{
    if (!file_) return;
    const Held held(files_);
    close();
    ::remove(beside_.c_str());
}

bool LockedFiles::NewFile::append(const std::string &text)
{
    is_whole_ = is_whole_ && write_blocks(files_, file_, text);
    return is_whole_;
}

bool LockedFiles::NewFile::close()
{
    const Held held(files_);
    std::vector<std::string> &paths = files_.being_written_;
    paths.erase(std::find(paths.begin(), paths.end(), path_));
    return fclose(std::exchange(file_, nullptr)) == 0;
}

bool LockedFiles::NewFile::finish()
{
    if (!file_) return false;
    const Held held(files_);
    const bool is_closed = close();             /* that writes what is still in memory */
    if (is_closed && is_whole_) {
        ::remove(path_.c_str());
        if (rename(beside_.c_str(), path_.c_str()) == 0) return true;
        struct stat found;
        if (stat(path_.c_str(), &found) != 0) return false;     /* the new one is the only one now */
    }
    ::remove(beside_.c_str());
    return false;
}

/* With the lock. */
bool LockedFiles::is_being_written(const std::string &path) const
{
    return std::find(being_written_.begin(), being_written_.end(), path) != being_written_.end();
}

FILE *LockedFiles::open_to_read(const std::string &path) const
{
    const std::string beside = unfinished(path);
    const Held held(*this);
    FILE *file = fopen(path.c_str(), "rb");
    if (!file && errno == ENOENT && !is_being_written(path) && is_finished(beside)) file = fopen(beside.c_str(), "rb");
    return file;
}

bool LockedFiles::read(const std::string &path, std::string &text, size_t max) const
{
    text.clear();
    OpenFile file(*this, open_to_read(path));
    if (!file.get()) return false;
    for (bool has_more = true; has_more && text.size() < max;) {
        const size_t had = text.size(), wanted = std::min(max - had, BLOCK_BYTES);
        text.resize(had + wanted);
        const Held held(*this);
        const size_t got = fread(&text[had], 1, wanted, file.get());
        text.resize(had + got);
        has_more = got == wanted;
    }
    if (ferror(file.get())) text.clear();
    return !ferror(file.get());
}

bool LockedFiles::read_whole(const std::string &path, std::string &text, size_t max) const
{
    if (read(path, text, max + 1) && text.size() <= max) return true;
    text.clear();
    return false;
}

bool LockedFiles::is_missing(const std::string &path) const
{
    const std::string beside = unfinished(path);
    const Held held(*this);
    struct stat found;
    if (stat(path.c_str(), &found) == 0 || errno != ENOENT) return false;
    return counts_for_nothing(beside);
}

bool LockedFiles::write(const std::string &path, const std::string &text) const
{
    NewFile file(*this, path);
    return file.append(text) && file.finish();
}

bool LockedFiles::append(const std::string &path, const std::string &text) const
{
    FILE *opened;
    {
        const Held held(*this);
        opened = fopen(path.c_str(), "ab");
    }
    OpenFile file(*this, opened);
    return opened && write_blocks(*this, opened, text) && file.close();
}

bool LockedFiles::look_at(const std::string &path, struct stat &found) const
{
    const Held held(*this);
    return stat(path.c_str(), &found) == 0;
}

bool LockedFiles::entries_in(const std::string &folder, std::vector<Entry> &entries) const
{
    entries.clear();
    {
        const Held held(*this);
        const std::unique_ptr<DIR, int (*)(DIR *)> open(opendir(folder.c_str()), closedir);     /* closed before the lock is given */
        if (!open) return false;
        while (const struct dirent *entry = readdir(open.get())) {
            if (strcmp(entry->d_name, ".") && strcmp(entry->d_name, "..")) entries.push_back({ entry->d_name, -1, false });
        }
    }
    for (size_t at = 0; at < entries.size(); at++) {
        if (at > 0 && at % FILES_BETWEEN_PAUSES == 0) pause_();
        struct stat found;
        if (!look_at(folder + "/" + entries[at].name, found)) continue;
        entries[at].bytes = (long)found.st_size;
        entries[at].is_folder = S_ISDIR(found.st_mode);
    }
    return true;
}

std::vector<LockedFiles::Entry> LockedFiles::saved_in(const std::string &folder, const std::string &ending) const
{
    std::vector<Entry> all, saved;
    entries_in(folder, all);
    for (const Entry &entry : all) {
        if (entry.is_folder || entry.bytes < 0) continue;
        if (ends_with(entry.name, ending)) saved.push_back(entry);
        if (!ends_with(entry.name, unfinished(ending)) || entry.bytes == 0) continue;
        const std::string name = entry.name.substr(0, entry.name.size() - unfinished("").size());
        const auto has_that_name = [&name](const Entry &other) { return other.name == name; };
        const Held held(*this);
        if (std::none_of(all.begin(), all.end(), has_that_name) && !is_being_written(folder + "/" + name)) {
            saved.push_back({ name, entry.bytes, false });
        }
    }
    std::sort(saved.begin(), saved.end(), [](const Entry &one, const Entry &other) { return one.name < other.name; });
    return saved;
}

/* The .tmp first: what is removed must not come back from there. */
bool LockedFiles::remove(const std::string &path) const
{
    const std::string beside = unfinished(path);
    const Held held(*this);
    const bool had_beside = !is_being_written(path) && ::remove(beside.c_str()) == 0;
    return ::remove(path.c_str()) == 0 || (errno == ENOENT && had_beside);
}

void LockedFiles::make_folder(const std::string &path) const
{
    const Held held(*this);
    mkdir(path.c_str(), 0775);
}
