#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  memory_words_test.cpp
 * @brief Host tests for the rows of the memory page, which only the watch puts in words like this; the rest is in
 *        memory_page_cases.tsv.
 */
#include "expect_text.h"

#include "apps/monitor/application/memory_words.h"

static AppRamRow app(uint32_t opens, uint32_t counted, int32_t worst_free, int32_t worst_largest)
{
    AppRamRow row = {};
    snprintf(row.app, sizeof(row.app), "Timer");
    row.opens = opens;
    row.counted = counted;
    row.worst_free = worst_free;
    row.worst_largest = worst_largest;
    return row;
}

TEST(words_of_a_failure_in_an_app)
{
    const MemoryFailure failure = { { 4096, 0, "malloc", "wifi", 1000 }, "BLE Scanner", { 0, 0 } };
    expect_text(memory_words::failure_title(failure), "4 KB for wifi");
    expect_text(memory_words::failure_detail(failure, 181), "BLE Scanner open, 3 min ago");
}

TEST(words_of_a_failure_outside_apps_and_tasks)
{
    MemoryFailure failure = { { 12, 0, "malloc", "(none)", 1000 }, "", { 0, 0 } };
    expect_text(memory_words::failure_title(failure), "12 B");
    expect_text(memory_words::failure_detail(failure, 1), "no app open, just now");
    failure.allocation.task[0] = '\0';
    expect_text(memory_words::failure_title(failure), "12 B");
}

TEST(words_of_a_failure_with_the_longest_names)
{
    const MemoryFailure failure = { { 1024, 0, "malloc", "a_task_15_chars", 0 }, "an app with a very long name..", {} };
    expect_text(memory_words::failure_title(failure), "1 KB for a_task_15_chars");
    expect_text(memory_words::failure_detail(failure, 0), "an app with a very long name.. open, just now");
}

TEST(words_of_an_app_name_the_largest_piece_only_when_it_changed)
{
    expect_text(memory_words::app_change(app(3, 2, -312, -1024)), "-312 B");
    expect_text(memory_words::app_detail(app(3, 2, -312, -1024)), "largest piece -1 KB, 3 opens");
    expect_text(memory_words::app_change(app(1, 1, 0, 0)), "0 B");
    expect_text(memory_words::app_detail(app(1, 1, 0, 0)), "1 open");
    expect_text(memory_words::app_change(app(2, 1, 2048, 1024)), "+2 KB");
    expect_text(memory_words::app_detail(app(2, 1, 2048, 1024)), "largest piece +1 KB, 2 opens");
}

TEST(words_of_an_app_that_was_never_counted_give_no_figure)
{
    expect_text(memory_words::app_change(app(1, 0, 0, 0)), "-");
    expect_text(memory_words::app_detail(app(1, 0, 0, 0)), "1 open, not measured yet");
}

TEST(words_of_the_graph)
{
    MemoryGraph graph = memory_graph({}, {});
    expect_text(memory_words::lowest(graph), memory_words::kNoHistory);
    expect_text(memory_words::graph_start(graph), "1 h ago");
    graph.lowest = { 0, 0 };
    expect_text(memory_words::lowest(graph), "Lowest: 0 KB, 0 KB in one piece");
}

#endif /* LIFECYCLE_HOST_TEST */
