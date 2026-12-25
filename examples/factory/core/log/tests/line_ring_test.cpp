#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  line_ring_test.cpp
 * @brief Host tests for LineRing: full by lines and by bytes, long lines, numbers across 2^32, no memory. Several
 *        tasks at once: line_ring_threads_test.cpp.
 */
#include "tools/host_test.h"

#include "core/log/line_ring.h"
#include "core/memory/tests/allocation_control.h"
#include "test_ring.h"

#include <cstdlib>
#include <deque>
#include <memory>
#include <random>
#include <string>

namespace {

/* "number:text " of each line. */
std::string lines_of(const LineRing &ring, const LogRange &range)
{
    std::string all;
    LogLine line;
    for (uint32_t i = 0; i < range.count; i++) {
        if (!ring.read(range.first + i, line)) all += "(gone) ";
        else all += std::to_string(line.number) + ":" + std::string(line.text, line.length) + " ";
    }
    return all;
}

std::string all_lines(const LineRing &ring) { return lines_of(ring, ring.tail(LineRing::kMostLines)); }

/* What is left of `text` as the only line. */
std::string kept_of(const std::string &text, size_t space)
{
    TestRing log(space);
    log.add(text);
    LogLine line;
    EXPECT_TRUE(log.ring.read(1, line));
    EXPECT_EQ(line.text[line.length], '\0');
    return std::string(line.text, line.length);
}

}  // namespace

TEST(line_ring_empty_has_nothing_to_read)
{
    TestRing log(100);
    LogLine line;
    EXPECT_FALSE(log.ring.read(0, line));
    EXPECT_FALSE(log.ring.read(1, line));
    EXPECT_EQ(log.ring.tail(200).count, 0u);
    EXPECT_EQ(log.ring.after(0).count, 0u);
    EXPECT_EQ(log.ring.after(0).last(), 0u);
    EXPECT_EQ(log.ring.after(7).count, 0u);
    EXPECT_EQ(log.ring.after(7).last(), 0u);
}

TEST(line_ring_keeps_one_line_with_its_number_and_time)
{
    TestRing log(100);
    test_now_ms() = 4711;
    log.add("hello");
    test_now_ms() = 4712;
    LogLine line;
    EXPECT_TRUE(log.ring.read(1, line));
    EXPECT_EQ(line.number, 1u);
    EXPECT_EQ(line.ms, 4711u);
    EXPECT_EQ(line.length, 5u);
    EXPECT_STREQ(line.text, "hello");
    EXPECT_FALSE(log.ring.read(0, line));
    EXPECT_FALSE(log.ring.read(2, line));
}

TEST(line_ring_keeps_200_lines_and_drops_the_oldest_at_201)
{
    TestRing log(1000);
    log.add_lines(200);
    EXPECT_EQ(log.ring.tail(1000).count, 200u);
    EXPECT_EQ(log.ring.tail(1000).first, 1u);
    log.add("y");
    LogLine line;
    EXPECT_EQ(log.ring.tail(1000).count, 200u);
    EXPECT_FALSE(log.ring.read(1, line));
    EXPECT_TRUE(log.ring.read(2, line));
    EXPECT_STREQ(line.text, "x");
    EXPECT_TRUE(log.ring.read(201, line));
    EXPECT_STREQ(line.text, "y");
}

TEST(line_ring_full_by_bytes_drops_as_many_old_lines_as_the_new_one_needs)
{
    TestRing log(10);
    log.add("aaa");
    log.add("bbb");
    log.add("cccc");                                       /* exactly full */
    EXPECT_EQ(all_lines(log.ring), "1:aaa 2:bbb 3:cccc ");
    log.add("d");
    EXPECT_EQ(all_lines(log.ring), "2:bbb 3:cccc 4:d ");
    log.add("eeeee");
    EXPECT_EQ(all_lines(log.ring), "3:cccc 4:d 5:eeeee ");
    log.add("ffff");
    EXPECT_EQ(all_lines(log.ring), "4:d 5:eeeee 6:ffff ");
}

TEST(line_ring_keeps_a_line_as_long_as_the_space_and_nothing_else)
{
    TestRing log(10);
    log.add("before");
    log.add("0123456789");
    EXPECT_EQ(all_lines(log.ring), "2:0123456789 ");
    log.add("z");
    EXPECT_EQ(all_lines(log.ring), "3:z ");
}

TEST(line_ring_cuts_a_line_longer_than_the_space)
{
    TestRing log(10);
    log.add("before");
    log.add("0123456789abc");
    EXPECT_EQ(all_lines(log.ring), "2:0123456789 ");
}

TEST(line_ring_cuts_a_line_longer_than_the_longest)
{
    const std::string longest(LogLine::kLongest, 'a');
    EXPECT_EQ(kept_of(longest, 1000), longest);
    EXPECT_EQ(kept_of(longest + "b", 1000), longest);
    EXPECT_EQ(kept_of(std::string(100000, 'a'), 1000), longest);
}

TEST(line_ring_cuts_before_a_utf8_character_that_does_not_fit)
{
    EXPECT_EQ(kept_of("1234567\xC5\xBC", 8), "1234567");                       /* 2 bytes, 1 fits */
    EXPECT_EQ(kept_of("123456\xC5\xBC", 8), "123456\xC5\xBC");                 /* fits exactly */
    EXPECT_EQ(kept_of("123456\xC5\xBCz", 8), "123456\xC5\xBC");
    EXPECT_EQ(kept_of("123456\xE2\x82\xAC", 8), "123456");                     /* 3 bytes, 2 fit */
    EXPECT_EQ(kept_of("12345\xF0\x9F\x98\x80", 8), "12345");                   /* 4 bytes, 3 fit */
    EXPECT_EQ(kept_of("1234\xF0\x9F\x98\x80z", 8), "1234\xF0\x9F\x98\x80");
    EXPECT_EQ(kept_of("\xF0\x9F\x98\x80", 3), "");                             /* not even the first */
    EXPECT_EQ(kept_of("\x80\x80\x80\x80\x80\x80\x80\x80\x80", 8), "\x80\x80\x80\x80\x80\x80\x80\x80");
}

TEST(line_ring_counts_empty_lines_like_others)
{
    TestRing log(4);
    log.add("");
    log.add("abcd");
    log.add("");
    EXPECT_EQ(all_lines(log.ring), "1: 2:abcd 3: ");
    for (int i = 0; i < 200; i++) log.add("");
    EXPECT_EQ(log.ring.tail(1000).count, 200u);
    log.add("efgh");
    EXPECT_EQ(lines_of(log.ring, log.ring.tail(2)), "203: 204:efgh ");
}

TEST(line_ring_keeps_a_nul_inside_a_line)
{
    const std::string text("ab\0cd", 5);
    EXPECT_EQ(kept_of(text, 100), text);
}

TEST(line_ring_goes_on_counting_after_many_rounds)
{
    TestRing log(37);
    for (uint32_t i = 1; i <= 100000; i++) log.add(std::to_string(i));
    const LogRange last = log.ring.tail(3);
    EXPECT_EQ(lines_of(log.ring, last), "99998:99998 99999:99999 100000:100000 ");
    EXPECT_EQ(last.last(), 100000u);
}

TEST(line_ring_reads_on_from_a_number)
{
    TestRing log(3);
    for (const char *text : { "a", "b", "c", "d", "e" }) log.add(text);
    EXPECT_EQ(lines_of(log.ring, log.ring.after(3)), "4:d 5:e ");              /* in the middle */
    EXPECT_EQ(lines_of(log.ring, log.ring.after(2)), "3:c 4:d 5:e ");          /* the line itself is gone, none missed */
    EXPECT_EQ(lines_of(log.ring, log.ring.after(1)), "3:c 4:d 5:e ");          /* gone */
    EXPECT_EQ(lines_of(log.ring, log.ring.after(0)), "3:c 4:d 5:e ");
    EXPECT_EQ(log.ring.after(4).count, 1u);
    for (const uint32_t none : { 5u, 6u, 1000u, 0x80000005u, 0xFFFFFFFFu }) {  /* the last one, and in the future */
        EXPECT_EQ(log.ring.after(none).count, 0u);
        EXPECT_EQ(log.ring.after(none).last(), 5u);                            /* where the caller goes on */
    }
}

TEST(line_ring_tail_gives_the_last_lines_oldest_first)
{
    TestRing log(100);
    for (const char *text : { "a", "b", "c" }) log.add(text);
    EXPECT_EQ(log.ring.tail(0).count, 0u);
    EXPECT_EQ(lines_of(log.ring, log.ring.tail(1)), "3:c ");
    EXPECT_EQ(lines_of(log.ring, log.ring.tail(2)), "2:b 3:c ");
    EXPECT_EQ(lines_of(log.ring, log.ring.tail(4)), "1:a 2:b 3:c ");
    EXPECT_EQ(lines_of(log.ring, log.ring.tail(0xFFFFFFFFu)), "1:a 2:b 3:c ");
}

TEST(line_ring_numbers_go_on_across_32_bits)
{
    TestRing log(4, 0xFFFFFFFFu - 2);
    for (const char *text : { "a", "b", "c", "d", "e" }) log.add(text);        /* ...FE, ...FF, 0, 1, 2 */
    EXPECT_EQ(all_lines(log.ring), "4294967295:b 0:c 1:d 2:e ");
    EXPECT_EQ(lines_of(log.ring, log.ring.after(0xFFFFFFFEu)), "4294967295:b 0:c 1:d 2:e ");
    EXPECT_EQ(lines_of(log.ring, log.ring.after(0xFFFFFFFFu)), "0:c 1:d 2:e ");
    EXPECT_EQ(lines_of(log.ring, log.ring.after(1)), "2:e ");
    EXPECT_EQ(lines_of(log.ring, log.ring.after(0xFFFFFF00u)), "4294967295:b 0:c 1:d 2:e ");   /* gone */
    EXPECT_EQ(log.ring.after(2).count, 0u);
    EXPECT_EQ(log.ring.after(2).last(), 2u);
    TestRing at_0(2, 0xFFFFFFFEu);
    for (const char *text : { "a", "b", "c" }) at_0.add(text);
    EXPECT_EQ(lines_of(at_0.ring, at_0.ring.after(0xFFFFFFFFu)), "0:b 1:c ");  /* the oldest is line 0 */
    LogLine line;
    EXPECT_FALSE(log.ring.read(0xFFFFFFFEu, line));
    EXPECT_FALSE(log.ring.read(3, line));
}

TEST(line_ring_without_memory_drops_lines_and_stays_empty)
{
    LineRing ring(test_clock);
    EXPECT_FALSE(ring.begin(nullptr, LineRing::block_bytes(100)));
    EXPECT_FALSE(ring.has_begun());
    ring.add("lost", 4);
    LogLine line;
    EXPECT_FALSE(ring.read(1, line));
    EXPECT_EQ(ring.after(0).count, 0u);
    EXPECT_EQ(ring.after(0).last(), 0u);
    EXPECT_EQ(ring.tail(200).count, 0u);
}

TEST(line_ring_drops_lines_before_begin_without_a_number)
{
    alignas(8) char block[LineRing::block_bytes(10)];
    LineRing ring(test_clock);
    ring.add("early", 5);
    EXPECT_TRUE(ring.begin(block, sizeof(block)));
    EXPECT_TRUE(ring.has_begun());
    ring.add("first", 5);
    EXPECT_EQ(all_lines(ring), "1:first ");
}

TEST(line_ring_refuses_a_block_it_cannot_use)
{
    const size_t largest = LineRing::block_bytes(LineRing::kMostText);
    const std::unique_ptr<void, void (*)(void *)> block(malloc(largest + 1), free);
    for (const size_t bytes : { (size_t)0, (size_t)1, LineRing::block_bytes(0), largest + 1 }) {
        LineRing ring(test_clock);
        EXPECT_FALSE(ring.begin(block.get(), bytes));
        ring.add("a", 1);
        EXPECT_EQ(ring.tail(1).count, 0u);
    }
    EXPECT_EQ(kept_of("ab", 1), "a");                      /* the smallest */
    LineRing ring(test_clock);
    EXPECT_TRUE(ring.begin(block.get(), largest));
}

TEST(line_ring_keeps_its_lines_when_begun_twice)
{
    TestRing log(10);
    log.add("kept");
    alignas(8) char other[LineRing::block_bytes(10)];
    EXPECT_FALSE(log.ring.begin(other, sizeof(other)));
    EXPECT_EQ(all_lines(log.ring), "1:kept ");
}

TEST(line_ring_uses_every_byte_of_the_largest_block)
{
    TestRing log(LineRing::kMostText);
    std::deque<std::string> expected;
    for (int i = 0; i < 1000; i++) {                       /* 200 of them are less than all the space: many rounds */
        expected.push_back(std::string(LogLine::kLongest, (char)('a' + i % 26)));
        log.add(expected.back());
        if (expected.size() > LineRing::kMostLines) expected.pop_front();
    }
    LogLine line;
    for (size_t i = 0; i < expected.size(); i++) {
        EXPECT_TRUE(log.ring.read((uint32_t)(801 + i), line));
        EXPECT_EQ(std::string(line.text, line.length), expected[i]);
    }
}

TEST(line_ring_agrees_with_a_simple_list_on_random_lines)
{
    std::mt19937 random(1);
    for (const size_t space : { (size_t)1, (size_t)7, (size_t)300, (size_t)16000 }) {
        TestRing log(space);
        std::deque<std::string> expected;
        size_t bytes = 0;
        uint32_t newest = 0;
        for (int i = 0; i < 3000; i++) {
            const std::string text(random() % (space < 300 ? space + 1 : LogLine::kLongest + 1), (char)('a' + i % 26));
            log.add(text);
            expected.push_back(text);
            bytes += text.size();
            newest++;
            while (bytes > space || expected.size() > LineRing::kMostLines) {
                bytes -= expected.front().size();
                expected.pop_front();
            }
            if (i % 50 != 0) continue;
            std::string wanted;
            uint32_t number = newest - (uint32_t)expected.size();
            for (const std::string &one : expected) wanted += std::to_string(++number) + ":" + one + " ";
            EXPECT_EQ(all_lines(log.ring), wanted);
        }
    }
}

TEST(line_ring_adding_and_reading_allocate_nothing)
{
    TestRing log(500);
    const std::string text(90, 'a');
    LogLine line;
    const AllocationCount allocations;
    for (int i = 0; i < 1000; i++) log.add(text);
    const LogRange range = log.ring.after(0);
    EXPECT_TRUE(log.ring.read(range.first, line));
    EXPECT_EQ(allocations.so_far(), 0u);
    const NoMemory no_memory;
    log.add(text);
    EXPECT_FALSE(no_memory.would_restart());
    EXPECT_TRUE(log.ring.read(1001, line));
}

TEST(line_ring_skips_what_went_while_it_was_read)
{
    TestRing log(3);
    for (const char *text : { "a", "b", "c" }) log.add(text);
    const LogRange range = log.ring.after(0);
    log.add("d");
    EXPECT_EQ(lines_of(log.ring, range), "(gone) 2:b 3:c ");
    EXPECT_EQ(lines_of(log.ring, log.ring.after(range.last())), "4:d ");       /* and the next call misses none */
}

#endif /* LIFECYCLE_HOST_TEST */
