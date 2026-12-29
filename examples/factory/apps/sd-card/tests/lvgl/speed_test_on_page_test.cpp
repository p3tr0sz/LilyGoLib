#if defined(LVGL_HOST_TEST)
/**
 * @file  speed_test_on_page_test.cpp
 * @brief The speed test on the page: its bar, its end, and no number that was not measured.
 */
#include "open_sd_card.h"
#include "tools/host_test.h"

using namespace sd_card;

namespace {

struct Mounted : OpenMounted {
    Mounted() { app.run(100); }
    int percent() { return app.percent_in(app.test_card()); }
    void run_until_it_reads()
    {
        const int before = card.file.reads;
        for (int i = 0; i < 1000 && card.file.reads == before; i++) app.run(10);
    }
    void test()
    {
        app.tap("Test speed");
        app.run(ENOUGH_MS);
    }
    std::string results() { return app.value("Write") + "|" + app.value("Read") + "|" + app.value("Status"); }
};

}   // namespace

TEST(sd_card_page_tests_the_speed_and_shows_how_far_it_is)
{
    Mounted open;
    EXPECT_EQ(open.results(), "||Not run");
    open.app.tap("Test speed");
    int last = open.percent();
    EXPECT_TRUE(last >= 0 && last < 20);
    const lv_obj_t *const button = open.app.button("Stop");
    for (int i = 0; i < 1000 && open.percent() >= 0; i++) {
        EXPECT_TRUE(open.percent() >= last);
        last = open.percent();
        EXPECT_EQ(open.app.value("Write"), "");             /* a row that comes would move "Stop" away from the finger */
        open.app.run(10);
    }
    EXPECT_TRUE(last > 90);
    EXPECT_EQ(open.results(), "400.0 KB/s|400.0 KB/s|Done");
    EXPECT_TRUE(open.app.button("Test speed") == button);
    EXPECT_FALSE(open.card.file.is_on_card);
}

TEST(sd_card_page_empties_the_results_for_the_next_test)
{
    Mounted open;
    open.test();
    open.app.tap("Test speed");
    EXPECT_EQ(open.results(), "--|--|Testing...");
    open.card.file.block_ms = 20;
    open.run_until_it_reads();
    EXPECT_FALSE(open.app.value("Write") == "--");
    EXPECT_EQ(open.app.value("Read"), "--");
    open.app.run(ENOUGH_MS);
    EXPECT_EQ(open.app.value("Read"), "200.0 KB/s");
}

TEST(sd_card_page_says_why_a_test_ended)
{
    Mounted no_file;
    no_file.card.file.when_created = FileStep::Failed;
    no_file.test();
    EXPECT_EQ(no_file.results(), "||No test file");
    Mounted full;
    full.card.file.bad_write = 20;
    full.card.file.how_bad = FileStep::Full;
    full.test();
    EXPECT_EQ(full.results(), "||Card is full");
    Mounted not_written;
    not_written.card.file.bad_write = 20;
    not_written.test();
    EXPECT_EQ(not_written.results(), "||Write failed");
    Mounted not_read;
    not_read.card.file.bad_read = 20;
    not_read.test();
    EXPECT_EQ(not_read.results(), "400.0 KB/s|Not measured|Read failed");
    not_read.card.file.bad_write = not_read.card.file.writes + 1;
    not_read.test();
    EXPECT_EQ(not_read.results(), "Not measured|Not measured|Write failed");
}

TEST(sd_card_page_stops_a_test_and_takes_its_file_away)
{
    Mounted open;
    open.app.tap("Test speed");
    while (!open.card.file.is_on_card) open.app.run(10);
    open.app.tap("Stop");
    EXPECT_EQ(open.results(), "||Stopped");
    EXPECT_FALSE(open.card.file.is_on_card);
    EXPECT_EQ(open.percent(), -1);
    const int writes = open.card.file.writes;
    open.app.run(ENOUGH_MS);
    EXPECT_EQ(open.card.file.writes, writes);
    EXPECT_EQ(open.results(), "||Stopped");
}

TEST(sd_card_page_loses_the_test_with_the_card)
{
    Mounted open;
    open.test();
    open.app.tap("Test speed");
    while (!open.card.file.is_on_card) open.app.run(10);
    open.card.is_in = false;
    open.app.run(100);                                      /* sooner than the next look: a step sees it */
    EXPECT_EQ(open.app.value("Card"), "No card");
    EXPECT_TRUE(words_on(open.app.test_card()).empty());
    open.card.is_in = true;
    open.card.mounted_hz = 4000000;
    open.app.run(LOOK_MS + 100);
    EXPECT_EQ(open.results(), "||Not run");
}
#endif /* LVGL_HOST_TEST */
