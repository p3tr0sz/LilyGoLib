/**
 * @file  locked_files.h
 * @brief Files on the card or the flash for a thread that is not the UI thread: every access has the board lock, so the UI
 *        thread cannot unmount the card inside it.
 *
 * The UI thread stands still meanwhile, so what is longer than BLOCK_BYTES is read and written in several steps, with the
 * lock given back between them. Call nothing here with a mutex held that the UI thread takes too: it has the board lock
 * already when it waits for that mutex, and each would wait for the other.
 *
 * A file is replaced as in hw_config.cpp: the new one is written beside it as <path>.tmp, then the old one is removed and
 * the new one renamed, as FAT cannot rename over a file. If the watch stops between those two, only the .tmp is there, whole:
 * read() and saved_in() take it, and the next NewFile gives it its name first. FAT writes the size of a file when it is
 * closed, so a .tmp of a stop before that has 0 bytes, and one of 0 bytes counts as not there.
 */
#pragma once

#include <cstddef>
#include <cstdio>
#include <string>
#include <vector>

#include <sys/stat.h>

class LockedFiles {
public:
    static constexpr size_t BLOCK_BYTES = 16 * 1024;
    static constexpr size_t FILES_BETWEEN_PAUSES = 8;           /* in a list */

    /* For the rest of the block. Nothing in there may wait for the UI thread or the network. The lock is recursive. */
    class Held {
    public:
        explicit Held(const LockedFiles &files) : files_(files) { files_.take_(); }
        ~Held() { files_.give_(); }
        Held(const Held &) = delete;
        Held &operator=(const Held &) = delete;

    private:
        const LockedFiles &files_;
    };

    /* Takes the place of the file at `path` in finish(), and is gone without a trace if that is not called. While it exists,
     * another one for the same path fails, and so does one for the path of a folder. */
    class NewFile {
    public:
        NewFile(const LockedFiles &files, const std::string &path);
        ~NewFile();
        NewFile(const NewFile &) = delete;
        NewFile &operator=(const NewFile &) = delete;

        bool append(const std::string &text);       /* false: this and finish() fail from now on */
        bool finish();          /* false: the file from before is there as it was, or if only the renaming failed, the .tmp */

    private:
        bool close();

        const LockedFiles &files_;
        const std::string path_, beside_;
        FILE *file_ = nullptr;
        bool is_whole_ = false;
    };

    struct Entry {
        std::string name;
        long bytes;             /* -1: the card does not say, or it has gone since */
        bool is_folder;
    };

    /* `pause` lets the UI thread have the lock: a thread that gives it and takes it again at once can be faster. */
    LockedFiles(void (*take)(void), void (*give)(void), void (*pause)(void)) : take_(take), give_(give), pause_(pause) {}

    /* Its first `max` bytes. false: there is none, or not all of them could be read; `text` is empty then. */
    bool read(const std::string &path, std::string &text, size_t max) const;
    bool read_whole(const std::string &path, std::string &text, size_t max) const;      /* false also if it is longer */
    /* Why a read failed. true: there is no such file; false: there is, or the card does not say. That is about the card
     * which is in now: whoever saves after that has the lock from before the read. */
    bool is_missing(const std::string &path) const;
    bool write(const std::string &path, const std::string &text) const;         /* a NewFile, finished */
    bool append(const std::string &path, const std::string &text) const;        /* false: perhaps a part of it is there */
    bool look_at(const std::string &path, struct stat &found) const;            /* false: it is not there */
    bool entries_in(const std::string &folder, std::vector<Entry> &entries) const;      /* without "." and ".." */
    std::vector<Entry> saved_in(const std::string &folder, const std::string &ending) const;    /* files, by name */
    bool remove(const std::string &path) const;
    void make_folder(const std::string &path) const;                            /* nothing if it is there */

private:
    bool is_being_written(const std::string &path) const;
    FILE *open_to_read(const std::string &path) const;

    void (*take_)(void);
    void (*give_)(void);
    void (*pause_)(void);
    mutable std::vector<std::string> being_written_;            /* used with the lock */
};
