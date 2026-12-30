/**
 * @file  full_card.h
 * @brief For tests of what happens to the files of a card that is full, or that somebody else wrote.
 */
#pragma once

#include <cstdio>
#include <signal.h>
#include <string>
#include <sys/resource.h>

/* A write past the first `bytes` of a file fails. */
struct FullCard {
    explicit FullCard(rlim_t bytes) : handler(signal(SIGXFSZ, SIG_IGN))
    {
        getrlimit(RLIMIT_FSIZE, &before);
        struct rlimit limit = before;
        limit.rlim_cur = bytes;
        setrlimit(RLIMIT_FSIZE, &limit);
    }
    ~FullCard()
    {
        setrlimit(RLIMIT_FSIZE, &before);
        signal(SIGXFSZ, handler);
    }

    void (*handler)(int);
    struct rlimit before;
};

inline void put_file(const std::string &path, const std::string &text)
{
    FILE *const file = fopen(path.c_str(), "wb");
    fputs(text.c_str(), file);
    fclose(file);
}
