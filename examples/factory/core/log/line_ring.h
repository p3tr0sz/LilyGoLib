/**
 * @file  line_ring.h
 * @brief The last lines of a log in one block of memory that is taken once: an index and, behind it, the text.
 *
 * Any task may add a line while others read. Adding never allocates and holds the lock only to copy one line; when
 * the lines or the bytes are full the oldest lines go. A reader copies one line at a time, so nobody waits while it
 * builds an answer or writes to a card. A line that went meanwhile is skipped, the others are still right.
 *
 * Lines are numbered from 1 on, without gaps; after 2^32 - 1 comes 0. The block is the owner's: it may be of a kind
 * of memory this class knows nothing of, and must stay for as long as the ring.
 */
#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <mutex>

struct LogLine {
    static constexpr size_t kLongest = 255;     /* bytes */

    uint32_t number;
    uint32_t ms;
    size_t length;
    char text[kLongest + 1];                    /* with a final 0; may hold others */
};

/* Lines that follow each other: first, first + 1 and so on. */
struct LogRange {
    uint32_t first;
    uint32_t count;
    /* Of an empty range, the line before `first`. */
    uint32_t last() const { return first + count - 1; }
};

class LineRing {
public:
    using Clock = uint32_t (*)();

    static constexpr uint32_t kMostLines = 200;
    static constexpr size_t kMostText = 65536;

    /* The block for `text_bytes` of text, 1 to kMostText. */
    static constexpr size_t block_bytes(size_t text_bytes) { return kMostLines * sizeof(Slot) + text_bytes; }

    /* `newest`: the number before that of the first line. */
    explicit LineRing(Clock now_ms, uint32_t newest = 0) : now_ms_(now_ms), newest_(newest) {}

    /* Until this has succeeded, lines are dropped without a number and there is nothing to read. Once.
     * `block`: aligned as malloc() does. false: no block, or one of a size that cannot be used. */
    bool begin(void *block, size_t bytes);
    bool has_begun() const { return ready_.load(std::memory_order_acquire); }

    /* Any task. A text longer than LogLine::kLongest, or than all the space, is cut there, before a UTF-8
     * character that would not be whole. */
    void add(const char *text, size_t length);

    /* The lines after `number` that are still there. None if `number` is not reached yet; all if it is so old that
     * the line after it is gone, and for 0 (just after 2^32 lines, only those since). */
    LogRange after(uint32_t number) const;

    /* The last `count` lines, or all if there are fewer. */
    LogRange tail(uint32_t count) const;

    /* false: that line is gone, or not there yet. */
    bool read(uint32_t number, LogLine &out) const;

    /* Calls use(line) for each line of `range` that is still there. The ring is not locked meanwhile. */
    template <typename Use>
    void for_each(const LogRange &range, Use use) const
    {
        LogLine line;
        for (uint32_t i = 0; i < range.count; i++) {
            if (read(range.first + i, line)) use(line);
        }
    }

private:
    struct Slot {
        uint32_t ms;
        uint16_t start;
        uint16_t length;
    };

    Slot &slot(uint32_t position) const { return slots_[(oldest_slot_ + position) % kMostLines]; }
    uint32_t oldest_number() const { return newest_ - count_ + 1; }
    void drop_oldest();
    void copy_in(size_t start, const char *text, size_t length);

    const Clock now_ms_;
    std::atomic<bool> ready_{false};            /* so that add() before begin() leaves the mutex alone */
    /* For everything below. On the watch it takes memory when it is made (GCC 8.4) or at its first lock (newer
     * libraries), so make the ring at the start; begin() locks it before any add() does. add() then takes none. */
    mutable std::mutex mutex_;
    Slot *slots_ = nullptr;
    char *text_ = nullptr;
    size_t space_ = 0;                          /* bytes at text_ */
    size_t used_ = 0;                           /* of them, in one piece that may go on at the beginning */
    uint32_t oldest_slot_ = 0;
    uint32_t count_ = 0;
    uint32_t newest_;
};
