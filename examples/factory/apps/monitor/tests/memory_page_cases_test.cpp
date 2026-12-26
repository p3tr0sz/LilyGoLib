#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  memory_page_cases_test.cpp
 * @brief The words, order and graph of the memory page against memory_page_cases.tsv, which
 *        tools/monitor_memory_test.mjs checks for the desktop too: so the two cannot say different things.
 */
#include "expect_text.h"

#include "apps/monitor/application/memory_graph.h"
#include "apps/monitor/application/memory_words.h"
#include "apps/monitor/application/worst_first.h"

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using Fields = std::vector<std::string>;

/* "a|b" and '|' give a and b, "" gives one empty field. */
static Fields split(const std::string &text, char at)
{
    Fields fields(1);
    for (const char c : text) {
        if (c == at) fields.emplace_back();
        else fields.back() += c;
    }
    return fields;
}

static Fields items(const std::string &text)
{
    return text.empty() ? Fields() : split(text, '|');
}

/* The cases of one function: what goes in, then what comes out. */
static std::vector<Fields> cases_of(const std::string &function)
{
    const std::string path = __FILE__;
    FILE *file = fopen((path.substr(0, path.rfind('/')) + "/memory_page_cases.tsv").c_str(), "r");
    EXPECT_TRUE(file != nullptr);
    std::vector<Fields> found;
    char line[1024];
    while (file && fgets(line, sizeof(line), file)) {
        std::string text = line;
        text.pop_back();                                    /* the end of the line */
        const Fields fields = split(text, '\t');
        if (fields[0] == function) found.emplace_back(fields.begin() + 1, fields.end());
    }
    if (file) fclose(file);
    EXPECT_TRUE(found.size() > 1);
    return found;
}

static uint32_t number(const std::string &text)
{
    return (uint32_t)strtoll(text.c_str(), nullptr, 10);
}

TEST(shared_cases_amounts_changes_and_ages)
{
    for (const Fields &f : cases_of("amount")) expect_text(memory_words::amount(number(f[0])), f[1]);
    for (const Fields &f : cases_of("change")) {
        expect_text(memory_words::change((int32_t)number(f[0])), f[1]);
    }
    for (const Fields &f : cases_of("age")) expect_text(memory_words::age(number(f[0])), f[1]);
    for (const Fields &f : cases_of("not_recorded")) {
        expect_text(memory_words::not_recorded(number(f[0])), f[1]);
    }
}

TEST(shared_cases_age_of_a_failure_past_the_49_days_of_its_clock)
{
    for (const Fields &f : cases_of("failure_age")) {
        EXPECT_EQ(memory_words::failure_age_s(number(f[0]), number(f[1])), number(f[2]));
    }
}

TEST(shared_cases_texts)
{
    const struct { const char *key; const char *text; } texts[] = {
        { "free", memory_words::kFree }, { "largest", memory_words::kLargest },
        { "bluetooth", memory_words::kBluetooth }, { "graphHelp", memory_words::kGraphHelp },
        { "noHistory", memory_words::kNoHistory }, { "failures", memory_words::kFailures },
        { "failuresHelp", memory_words::kFailuresHelp }, { "noFailures", memory_words::kNoFailures },
        { "apps", memory_words::kApps }, { "appsHelp", memory_words::kAppsHelp }, { "noApps", memory_words::kNoApps },
        { "busy", memory_words::kBusy },
    };
    const std::vector<Fields> wanted = cases_of("text");
    EXPECT_EQ(wanted.size(), sizeof(texts) / sizeof(texts[0]));
    for (size_t i = 0; i < wanted.size() && i < sizeof(texts) / sizeof(texts[0]); i++) {
        expect_text(texts[i].key, wanted[i][0]);
        expect_text(texts[i].text, wanted[i][1]);
    }
}

TEST(shared_cases_order_of_apps)
{
    for (const Fields &f : cases_of("order")) {
        std::vector<AppRamRow> apps;
        for (const std::string &item : items(f[0])) {
            const Fields of = split(item, ':');
            AppRamRow app = {};
            snprintf(app.app, sizeof(app.app), "%s", of[0].c_str());
            app.counted = number(of[1]);
            app.worst_free = (int32_t)number(of[2]);
            app.worst_largest = (int32_t)number(of[3]);
            apps.push_back(app);
        }
        sort_worst_first(apps);
        std::string names;
        for (const AppRamRow &app : apps) names += (names.empty() ? "" : "|") + std::string(app.app);
        expect_text(names, f[1]);
    }
}

static std::string figures(const GraphColumn &column)
{
    return column.is_gap() ? "-" : std::to_string(column.free_kb) + ":" + std::to_string(column.largest_kb);
}

static std::string stretches(const MemoryGraph &graph)
{
    std::string text;
    for (size_t from = 0, to; from < graph.columns.size(); from = to) {
        for (to = from + 1; to < graph.columns.size() && graph.columns[to] == graph.columns[from];) to++;
        text += (from ? "|" : "") + std::to_string(to - from) + "x" + figures(graph.columns[from]);
    }
    return text;
}

TEST(shared_cases_lowest)
{
    for (const Fields &f : cases_of("lowest")) {
        MemoryGraph graph;
        graph.lowest = { (uint16_t)number(f[0]), (uint16_t)number(f[1]) };
        expect_text(memory_words::lowest(graph), f[2]);
    }
}

TEST(shared_cases_graph)
{
    for (const Fields &f : cases_of("graph")) {
        std::vector<RamSample> history;
        for (const std::string &item : items(f[1])) {
            const Fields of = split(item, ':');
            history.push_back({ number(of[0]), number(of[1]) * 1024 + 1023, number(of[2]) * 1024 });
        }
        const Fields now = split(f[0], ':');
        const MemoryGraph graph = memory_graph(history, { number(now[0]), number(now[1]) * 1024 + 1023,
                                                          number(now[2]) * 1024 });
        EXPECT_EQ(graph.hours, number(f[2]));
        EXPECT_EQ(graph.top_kb, number(f[3]));
        expect_text(figures(graph.lowest), f[4]);
        expect_text(stretches(graph), f[5]);
    }
}

#endif /* LIFECYCLE_HOST_TEST */
