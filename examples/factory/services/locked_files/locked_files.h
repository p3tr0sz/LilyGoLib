/**
 * @file  locked_files.h
 * @brief Files on the card or the flash for a thread that is not the UI thread: every access has the board lock, so the UI
 *        thread cannot unmount the card inside it.
 *
 * The UI thread stands still meanwhile, so what is longer than BLOCK_BYTES is read and written in several steps, with the
 * lock given back between them. Call nothing here with a mutex held that the UI thread takes too: it has the board lock
 * already when it waits for that mutex, and each would wait for the other.
 */
#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include <sys/stat.h>

class LockedFiles {
public:
    static constexpr size_t BLOCK_BYTES = 16 * 1024;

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

    constexpr LockedFiles(void (*take)(void), void (*give)(void)) : take_(take), give_(give) {}

    bool read(const std::string &path, std::string &text, size_t max) const;    /* its first max bytes. false: none */
    bool write(const std::string &path, const std::string &text) const;         /* false: not all of it is there */
    bool append(const std::string &path, const std::string &text) const;
    bool look_at(const std::string &path, struct stat &found) const;            /* false: it is not there */
    bool names_in(const std::string &folder, std::vector<std::string> &names) const;    /* without "." and ".." */
    bool remove(const std::string &path) const;
    void make_folder(const std::string &path) const;                            /* nothing if it is there */

private:
    bool put(const std::string &path, const char *mode, const std::string &text) const;

    void (*take_)(void);
    void (*give_)(void);
};
