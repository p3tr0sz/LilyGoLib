#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  line_ring_threads_test.cpp
 * @brief Host tests for LineRing with tasks that add while others read; also under the thread sanitizer.
 */
#include "tools/host_test.h"

#include "core/log/line_ring.h"
#include "test_ring.h"

#include <atomic>
#include <string>
#include <thread>
#include <vector>

namespace {

constexpr int kWriters = 4;
constexpr int kLinesEach = 5000;

/* "<writer> <count> " and then the writer's letter, as many as the count says: a mixed line cannot pass. */
std::string line_of(int writer, int count)
{
    return std::to_string(writer) + " " + std::to_string(count) + " " +
           std::string((size_t)(count % 90), (char)('a' + writer));
}

struct Reader {
    uint32_t after = 0;
    int last_count[kWriters] = { -1, -1, -1, -1 };
    int wrong = 0;

    void read_new_lines(const LineRing &ring)
    {
        const LogRange range = ring.after(after);
        LogLine line;
        for (uint32_t i = 0; i < range.count; i++) {
            if (ring.read(range.first + i, line)) check(line, range.first + i);
        }
        after = range.last();
    }

    void check(const LogLine &line, uint32_t number)
    {
        int writer = -1, count = -1;
        const bool parsed = sscanf(line.text, "%d %d", &writer, &count) == 2 && writer >= 0 && writer < kWriters;
        if (!parsed || line.number != number || line_of(writer, count) != line.text || count <= last_count[writer]) {
            wrong++;
            return;
        }
        last_count[writer] = count;
    }
};

}  // namespace

TEST(line_ring_stays_whole_while_several_threads_add_and_read)
{
    TestRing log(2000);
    std::atomic<int> writing{kWriters};
    std::vector<std::thread> threads;
    for (int writer = 0; writer < kWriters; writer++) {
        threads.emplace_back([&, writer] {
            for (int count = 0; count < kLinesEach; count++) {
                log.add(line_of(writer, count));
                if (count % 64 == 0) std::this_thread::yield();
            }
            writing--;
        });
    }
    Reader readers[2];
    for (Reader &reader : readers) {
        threads.emplace_back([&] {
            while (writing > 0) reader.read_new_lines(log.ring);
            reader.read_new_lines(log.ring);
        });
    }
    for (std::thread &thread : threads) thread.join();
    for (const Reader &reader : readers) {
        EXPECT_EQ(reader.wrong, 0);
        EXPECT_EQ(reader.after, (uint32_t)(kWriters * kLinesEach));
    }
}

TEST(line_ring_can_begin_while_others_already_add)
{
    alignas(8) char block[LineRing::block_bytes(100)];
    LineRing ring(test_clock);
    std::atomic<bool> stop{false};
    std::thread writer([&] {
        while (!stop) ring.add("line", 4);
    });
    EXPECT_TRUE(ring.begin(block, sizeof(block)));
    while (ring.after(0).last() < 100) std::this_thread::yield();
    stop = true;
    writer.join();
    EXPECT_EQ(ring.tail(200).count, 25u);
}

#endif /* LIFECYCLE_HOST_TEST */
