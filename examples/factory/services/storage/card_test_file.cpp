#include "card_test_file.h"

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>

#include <fcntl.h>
#include <unistd.h>

bool CardTestFile::name_it(int number)
{
    const int length = snprintf(path_.data(), path_.size(), "%s/lilygo-speed-test-%d.tmp", folder_, number);
    return length > 0 && static_cast<size_t>(length) < path_.size();
}

/* It begins with the block that every test begins with. */
bool CardTestFile::was_left_behind(const uint8_t *block, size_t bytes) const
{
    const int file = open(path_.data(), O_RDONLY);
    if (file < 0) return false;
    size_t same = 0;
    std::array<uint8_t, 256> piece;
    while (same < bytes) {
        const size_t wanted = std::min(piece.size(), bytes - same);
        const ssize_t got = ::read(file, piece.data(), wanted);
        if (got != static_cast<ssize_t>(wanted) || memcmp(piece.data(), block + same, wanted) != 0) break;
        same += wanted;
    }
    close(file);
    return same == bytes;
}

FileStep CardTestFile::create(const uint8_t *block, size_t bytes)
{
    if (is_there_) return FileStep::Failed;
    for (int number = 1; number <= MOST_NAMES && file_ == NOT_OPEN; number++) {
        if (!name_it(number)) return FileStep::Failed;
        if (was_left_behind(block, bytes)) unlink(path_.data());
        file_ = open(path_.data(), O_RDWR | O_CREAT | O_EXCL, 0666);
        if (file_ < 0 && errno != EEXIST) return FileStep::Failed;
    }
    if (file_ < 0) return FileStep::Failed;
    is_there_ = true;
    FileStep first = write(block, bytes);
    if (first == FileStep::Ok && fsync(file_) != 0) first = FileStep::Failed;   /* from here on a cut can be told */
    if (first != FileStep::Ok) remove();
    return first;
}

/* The FAT driver says that a card is full with fewer bytes and no error. */
FileStep CardTestFile::write(const uint8_t *block, size_t bytes)
{
    if (file_ < 0) return FileStep::Failed;
    errno = 0;
    const ssize_t written = ::write(file_, block, bytes);
    if (written == static_cast<ssize_t>(bytes)) return FileStep::Ok;
    return errno == 0 || errno == ENOSPC ? FileStep::Full : FileStep::Failed;
}

bool CardTestFile::close_it()
{
    if (file_ < 0) return false;
    const bool is_closed = close(file_) == 0;
    file_ = NOT_OPEN;
    return is_closed;
}

FileStep CardTestFile::end_writing()
{
    return close_it() ? FileStep::Ok : FileStep::Failed;
}

bool CardTestFile::start_reading()
{
    if (!is_there_ || file_ >= 0) return false;
    file_ = open(path_.data(), O_RDONLY);
    return file_ >= 0;
}

bool CardTestFile::read(uint8_t *block, size_t bytes)
{
    return file_ >= 0 && ::read(file_, block, bytes) == static_cast<ssize_t>(bytes);
}

void CardTestFile::remove()
{
    if (!is_there_) return;
    close_it();
    unlink(path_.data());
    is_there_ = false;
}
