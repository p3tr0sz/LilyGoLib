#include "card_test_file.h"

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {

/* At the start of the file, for the next test and for a person who finds it. The number of the test comes after it. */
constexpr char MARK[] = "Left behind by the SD card speed test of this watch. It can be deleted.\n";
constexpr size_t MARK_BYTES = sizeof(MARK) - 1;

struct Head {
    std::array<char, MARK_BYTES> mark;
    std::array<uint8_t, sizeof(uint32_t)> test;
};
static_assert(sizeof(Head) == MARK_BYTES + sizeof(uint32_t), "as it is in the file");

typedef std::array<uint8_t, 256> Piece;
static_assert(sizeof(Piece) >= sizeof(Head), "the number of the test is in the first piece");

Head head_of(uint32_t test)
{
    Head head;
    memcpy(head.mark.data(), MARK, MARK_BYTES);
    memcpy(head.test.data(), &test, sizeof(test));
    return head;
}

/* It begins with the block that every test begins with, but for the number of the test. */
bool was_left_behind(const char *path, const uint8_t *block, size_t bytes)
{
    const int file = open(path, O_RDONLY);
    if (file < 0) return false;
    size_t same = 0;
    Piece piece;
    while (same < bytes) {
        const size_t wanted = std::min(piece.size(), bytes - same);
        const ssize_t got = ::read(file, piece.data(), wanted);
        if (got != static_cast<ssize_t>(wanted)) break;
        if (same == 0) memcpy(piece.data() + MARK_BYTES, block + MARK_BYTES, sizeof(Head::test));
        if (memcmp(piece.data(), block + same, wanted) != 0) break;
        same += wanted;
    }
    close(file);
    return same == bytes;
}

}   // namespace

CardTestFile::Path CardTestFile::path_of(int number) const
{
    Path path;
    const int length = snprintf(path.data(), path.size(), "%s/lilygo-speed-test-%d.tmp", folder_, number);
    if (length < 0 || static_cast<size_t>(length) >= path.size()) path[0] = '\0';
    return path;
}

FileStep CardTestFile::create(uint8_t *block, size_t bytes, uint32_t test)
{
    if (is_there() || bytes < sizeof(Head)) return FileStep::Failed;
    const Head head = head_of(test);
    memcpy(block, &head, sizeof(head));
    int number = 0;
    Path path;
    while (number < MOST_NAMES && file_ == NOT_OPEN) {
        path = path_of(++number);
        if (was_left_behind(path.data(), block, bytes)) unlink(path.data());
        file_ = open(path.data(), O_RDWR | O_CREAT | O_EXCL, 0666);
        if (file_ < 0 && errno != EEXIST) return FileStep::Failed;
    }
    if (file_ < 0) return FileStep::Failed;
    length_ = in_doubt_ = 0;
    is_written_ = true;
    const FileStep written = write(block, bytes);
    const bool is_closed = close();
    if (is_closed && written == FileStep::Ok) {
        number_ = number;
        test_ = test;
        return FileStep::Ok;
    }
    unlink(path.data());                                    /* made a moment ago, and there is nothing in it to know it by */
    return written == FileStep::Ok ? FileStep::Failed : written;
}

bool CardTestFile::is_mine(int file) const
{
    struct stat now;
    if (fstat(file, &now) != 0 || now.st_size < off_t(length_) || now.st_size > off_t(length_ + in_doubt_)) return false;
    Head head;
    const Head mine = head_of(test_);
    return ::read(file, &head, sizeof(head)) == ssize_t(sizeof(head)) && memcmp(&head, &mine, sizeof(head)) == 0;
}

/* Never makes a file nor cuts one. */
bool CardTestFile::open_mine(int how, uint32_t at)
{
    if (!is_there() || file_ != NOT_OPEN) return false;
    file_ = open(path_of(number_).data(), how);
    if (file_ < 0) return false;
    if (is_mine(file_) && lseek(file_, at, SEEK_SET) == off_t(at)) return true;
    close();
    return false;
}

bool CardTestFile::open_to_write()
{
    return open_mine(O_RDWR, length_);
}

bool CardTestFile::open_to_read(uint32_t from)
{
    return open_mine(O_RDONLY, from);
}

/* The FAT driver says that a card is full with fewer bytes and no error. */
FileStep CardTestFile::write(const uint8_t *block, size_t bytes)
{
    if (file_ < 0) return FileStep::Failed;
    errno = 0;
    in_doubt_ += bytes;
    const ssize_t written = ::write(file_, block, bytes);
    if (written == static_cast<ssize_t>(bytes)) return FileStep::Ok;
    is_written_ = false;
    return errno == 0 || errno == ENOSPC ? FileStep::Full : FileStep::Failed;
}

bool CardTestFile::read(uint8_t *block, size_t bytes)
{
    return file_ >= 0 && ::read(file_, block, bytes) == static_cast<ssize_t>(bytes);
}

bool CardTestFile::close()
{
    if (file_ < 0) return false;
    const bool is_closed = ::close(file_) == 0;
    file_ = NOT_OPEN;
    if (is_closed && is_written_) {
        length_ += in_doubt_;
        in_doubt_ = 0;
    }
    return is_closed;
}

void CardTestFile::remove()
{
    if (file_ >= 0) close();
    const bool is_mine_still = open_mine(O_RDONLY, 0);
    if (is_mine_still) {
        close();
        unlink(path_of(number_).data());
    }
    number_ = 0;
}

void CardTestFile::forget()
{
    if (file_ >= 0) close();
    number_ = 0;
}
