/**
 * @file  line_ring.cpp
 * @brief The last lines of a log in one block of memory (line_ring.h).
 */
#include "line_ring.h"

#include <algorithm>
#include <cstring>
#include <new>

/* The most bytes of `text`, up to `limit`, that do not end inside a UTF-8 character. */
static size_t whole_characters(const char *text, size_t length, size_t limit)
{
    if (length <= limit) return length;
    size_t end = limit;
    while (end > 0 && limit - end < 3 && ((unsigned char)text[end] & 0xC0) == 0x80) end--;
    const bool begins_a_character = ((unsigned char)text[end] & 0xC0) != 0x80;
    return begins_a_character ? end : limit;    /* else this is not UTF-8: cut anywhere */
}

bool LineRing::begin(void *block, size_t bytes)
{
    if (!block || bytes <= block_bytes(0) || bytes > block_bytes(kMostText) || ready_) return false;
    const std::lock_guard<std::mutex> lock(mutex_);
    slots_ = new (block) Slot[kMostLines];
    text_ = static_cast<char *>(block) + block_bytes(0);
    space_ = bytes - block_bytes(0);
    ready_.store(true, std::memory_order_release);
    return true;
}

void LineRing::drop_oldest()
{
    used_ -= slot(0).length;
    oldest_slot_ = (oldest_slot_ + 1) % kMostLines;
    count_--;
}

void LineRing::copy_in(size_t start, const char *text, size_t length)
{
    const size_t before_the_end = std::min(length, space_ - start);
    memcpy(text_ + start, text, before_the_end);
    memcpy(text_, text + before_the_end, length - before_the_end);
}

void LineRing::add(const char *text, size_t length)
{
    if (!ready_.load(std::memory_order_acquire)) return;
    const std::lock_guard<std::mutex> lock(mutex_);
    length = whole_characters(text, length, std::min(LogLine::kLongest, space_));
    while (count_ == kMostLines || used_ + length > space_) drop_oldest();
    const size_t start = count_ ? (slot(0).start + used_) % space_ : 0;
    copy_in(start, text, length);
    slot(count_) = { now_ms_(), (uint16_t)start, (uint16_t)length };
    used_ += length;
    count_++;
    newest_++;
}

LogRange LineRing::after(uint32_t number) const
{
    if (!ready_.load(std::memory_order_acquire)) return { newest_ + 1, 0 };
    const std::lock_guard<std::mutex> lock(mutex_);
    const uint32_t newer = newest_ - number;     /* right across the overflow of the numbers too */
    if (newer <= count_) return { number + 1, newer };
    return number < oldest_number() ? LogRange{ oldest_number(), count_ } : LogRange{ newest_ + 1, 0 };
}

LogRange LineRing::tail(uint32_t count) const
{
    if (!ready_.load(std::memory_order_acquire)) return { newest_ + 1, 0 };
    const std::lock_guard<std::mutex> lock(mutex_);
    const uint32_t lines = std::min(count, count_);
    return { newest_ - lines + 1, lines };
}

bool LineRing::read(uint32_t number, LogLine &out) const
{
    if (!ready_.load(std::memory_order_acquire)) return false;
    const std::lock_guard<std::mutex> lock(mutex_);
    const uint32_t position = number - oldest_number();
    if (position >= count_) return false;
    const Slot &line = slot(position);
    const size_t before_the_end = std::min<size_t>(line.length, space_ - line.start);
    memcpy(out.text, text_ + line.start, before_the_end);
    memcpy(out.text + before_the_end, text_, line.length - before_the_end);
    out.text[line.length] = '\0';
    out.number = number;
    out.ms = line.ms;
    out.length = line.length;
    return true;
}
