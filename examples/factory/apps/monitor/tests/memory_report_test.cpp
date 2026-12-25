#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  memory_report_test.cpp
 * @brief Host tests for the JSON of GET /api/memory.
 */
#include "tools/host_test.h"

#include "apps/monitor/application/memory_report.h"
#include "core/memory/tests/allocation_control.h"

static AppRamRow row(const char *app, int32_t worst_free, int32_t worst_largest)
{
    AppRamRow out = {};
    snprintf(out.app, sizeof(out.app), "%s", app);
    out.opens = 3;
    out.refusals = 1;
    out.counted = 2;
    out.last_free = -8;
    out.worst_free = worst_free;
    out.worst_largest = worst_largest;
    return out;
}

TEST(report_of_a_watch_that_just_started)
{
    const std::string json = memory_report_json({});
    EXPECT_STREQ(json.c_str(),
                 "{\"uptime_s\":0,\"free\":0,\"largest\":0,\"failures\":[],\"dropped\":0,\"apps\":[],"
                 "\"history\":{\"every_s\":60,\"at_s\":[],\"free_kb\":[],\"largest_kb\":[]}}");
}

TEST(report_lists_a_failure_with_names_that_need_escaping)
{
    MemorySnapshot memory;
    memory.failures.push_back({ { 4096, 2052, "heap_caps_malloc", "a\"b\\\x01", 1234 }, "NFC", { 5000, 3000 } });
    memory.dropped = 7;
    const std::string json = memory_report_json(memory);
    EXPECT_TRUE(json.find("\"failures\":[{\"size\":4096,\"caps\":2052,\"function\":\"heap_caps_malloc\","
                          "\"task\":\"a\\\"b\\\\\\u0001\",\"app\":\"NFC\",\"uptime_ms\":1234,\"free\":5000,"
                          "\"largest\":3000}],\"dropped\":7") != std::string::npos);
}

TEST(report_puts_the_app_that_lost_most_first)
{
    MemorySnapshot memory;
    memory.apps = { row("Even", 0, 0), row("Leaks", -2048, 0), row("Splits", -10, -900), row("Fine", -10, -20) };
    const std::string json = memory_report_json(memory);
    const size_t leaks = json.find("Leaks"), splits = json.find("Splits"), fine = json.find("Fine"),
                 even = json.find("Even");
    EXPECT_TRUE(leaks < splits && splits < fine && fine < even && even != std::string::npos);
    EXPECT_TRUE(json.find("{\"app\":\"Leaks\",\"opens\":3,\"refusals\":1,\"failures\":0,\"counted\":2,\"last_free\":-8,"
                          "\"worst_free\":-2048,\"last_largest\":0,\"worst_largest\":0}") != std::string::npos);
}

TEST(report_gives_the_history_in_whole_kilobytes_with_its_times)
{
    MemorySnapshot memory;
    memory.uptime_s = 28920;
    memory.history = { { 60, 40960, 20480 }, { 28860, 40959, 1023 } };
    const std::string json = memory_report_json(memory);
    EXPECT_TRUE(json.find("{\"uptime_s\":28920,") == 0);
    EXPECT_TRUE(json.find("\"at_s\":[60,28860],\"free_kb\":[40,39],\"largest_kb\":[20,0]") != std::string::npos);
}

TEST(report_of_a_full_day_takes_no_more_room_than_it_says)
{
    MemorySnapshot memory;
    memory.failures.assign(16, { { UINT32_MAX, UINT32_MAX, "heap_caps_malloc", "a task's name..", UINT32_MAX },
                                 "an app with a very long name...", { UINT32_MAX, UINT32_MAX } });
    memory.apps.assign(64, row("an app with a very long name...", INT32_MIN, INT32_MIN));
    memory.history.assign(RamHistory::kSamples, { UINT32_MAX, 999 * 1024, 999 * 1024 });
    const PeakMemory peak;
    const std::string json = memory_report_json(memory);
    EXPECT_TRUE(json.size() > 20000);
    EXPECT_TRUE(peak.so_far() <= kMemoryReportRoom);
    EXPECT_TRUE(peak.so_far() > kMemoryReportRoom / 4);              /* and not far too much */
}

TEST(report_keeps_the_largest_numbers_whole)
{
    MemorySnapshot memory;
    memory.failures.push_back({ { UINT32_MAX, UINT32_MAX, "", "", UINT32_MAX }, "", { 0, 0 } });
    memory.apps = { row("", INT32_MIN, INT32_MAX) };
    const std::string json = memory_report_json(memory);
    EXPECT_TRUE(json.find("{\"size\":4294967295,\"caps\":4294967295,\"function\":\"\",\"task\":\"\",\"app\":\"\","
                          "\"uptime_ms\":4294967295,") != std::string::npos);
    EXPECT_TRUE(json.find("\"worst_free\":-2147483648,") != std::string::npos);
    EXPECT_TRUE(json.find("\"worst_largest\":2147483647}") != std::string::npos);
}

#endif /* LIFECYCLE_HOST_TEST */
