#if defined(DISPLAY_SPEED_HOST_TEST)
/**
 * @file  display_speed_host_test.cpp
 * @brief Host test of the "Display speed" setting (display_speed.cpp).
 *
 * The setting only reaches outside itself for its config file and the log, so
 * both are faked here: the file is one string, the log a list of lines.
 *
 * Build/run: examples/factory/tools/run_display_speed_host_test.sh
 */
#include "host_test.h"
#include "../display_speed.h"
#include "../hw_config.h"
#include "../lifecycle/lifecycle_log.h"

#include <stdlib.h>
#include <string>
#include <vector>

/* ---- the fakes ---- */

static bool s_file_exists = false;
static std::string s_file;
static std::vector<std::string> s_log;

bool hw_config_read(const char *name, std::string &out)
{
    if (!s_file_exists || strcmp(name, "display.json") != 0) return false;
    out = s_file;
    return true;
}

bool hw_config_write(const char *name, const std::string &data)
{
    if (strcmp(name, "display.json") != 0) return false;
    s_file_exists = true;
    s_file = data;
    return true;
}

/* Enough JSON for {"speed":3}: the number after "<key>": . */
bool cfg_json_num(const std::string &obj, const char *key, double *out)
{
    const std::string quoted = std::string("\"") + key + "\":";
    const size_t at = obj.find(quoted);
    if (at == std::string::npos) return false;
    const char *start = obj.c_str() + at + quoted.size();
    char *end = nullptr;
    const double value = strtod(start, &end);
    if (end == start) return false;
    *out = value;
    return true;
}

void lifecycle_log(const char *line)
{
    s_log.push_back(line);
}

static void no_saved_choice(void)
{
    s_file_exists = false;
    s_file.clear();
    s_log.clear();
}

static void saved_file(const char *json)
{
    s_file_exists = true;
    s_file = json;
    s_log.clear();
}

/* ---- the saved choice ---- */

TEST(a_watch_with_no_saved_choice_runs_fast)
{
    no_saved_choice();
    EXPECT_EQ(DISPLAY_SPEED_FAST, display_speed_saved());
    EXPECT_EQ(68, display_speed_boot_rows());
    EXPECT_EQ(DISPLAY_SPEED_FAST, display_speed_active());
}

TEST(a_choice_saved_by_an_older_build_keeps_its_meaning)
{
    saved_file("{\"speed\":0}");
    EXPECT_EQ(DISPLAY_SPEED_FAST, display_speed_saved());
    saved_file("{\"speed\":1}");
    EXPECT_EQ(DISPLAY_SPEED_BALANCED, display_speed_saved());
    saved_file("{\"speed\":2}");
    EXPECT_EQ(DISPLAY_SPEED_SAVE_MEMORY, display_speed_saved());
}

TEST(extra_fast_is_saved_as_3)
{
    saved_file("{\"speed\":3}");
    EXPECT_EQ(DISPLAY_SPEED_EXTRA_FAST, display_speed_saved());
}

TEST(a_saved_value_that_is_no_speed_reads_as_fast)
{
    saved_file("{\"speed\":4}");
    EXPECT_EQ(DISPLAY_SPEED_FAST, display_speed_saved());
    saved_file("{\"speed\":-1}");
    EXPECT_EQ(DISPLAY_SPEED_FAST, display_speed_saved());
    saved_file("{\"brightness\":2}");
    EXPECT_EQ(DISPLAY_SPEED_FAST, display_speed_saved());
    saved_file("");
    EXPECT_EQ(DISPLAY_SPEED_FAST, display_speed_saved());
}

TEST(saving_a_speed_writes_what_the_next_boot_reads)
{
    for (int value = 0; value < DISPLAY_SPEED_COUNT; value++) {
        no_saved_choice();
        const display_speed_t speed = display_speed_at_option(display_speed_option_of((display_speed_t)value));
        display_speed_save(speed);
        const std::string written = "{\"speed\":" + std::to_string(value) + "}";
        EXPECT_STREQ(written.c_str(), s_file.c_str());
        EXPECT_EQ(speed, display_speed_saved());
    }
}

TEST(saving_something_that_is_no_speed_writes_nothing)
{
    no_saved_choice();
    display_speed_save(DISPLAY_SPEED_COUNT);
    EXPECT_FALSE(s_file_exists);
}

/* ---- the draw buffer each speed asks for ---- */

TEST(each_speed_asks_for_its_rows)
{
    saved_file("{\"speed\":3}");
    EXPECT_EQ(84, display_speed_boot_rows());
    EXPECT_EQ(DISPLAY_SPEED_EXTRA_FAST, display_speed_active());
    saved_file("{\"speed\":0}");
    EXPECT_EQ(68, display_speed_boot_rows());
    EXPECT_EQ(DISPLAY_SPEED_FAST, display_speed_active());
    saved_file("{\"speed\":1}");
    EXPECT_EQ(42, display_speed_boot_rows());
    EXPECT_EQ(DISPLAY_SPEED_BALANCED, display_speed_active());
    saved_file("{\"speed\":2}");
    EXPECT_EQ(0, display_speed_boot_rows());
    EXPECT_EQ(DISPLAY_SPEED_SAVE_MEMORY, display_speed_active());
}

TEST(every_speed_asks_for_an_even_number_of_rows)
{
    for (int value = 0; value < DISPLAY_SPEED_COUNT; value++) {
        saved_file(("{\"speed\":" + std::to_string(value) + "}").c_str());
        EXPECT_EQ(0, display_speed_boot_rows() % 2);
    }
}

TEST(the_active_speed_is_the_one_booted_with_not_the_one_saved_since)
{
    saved_file("{\"speed\":0}");
    display_speed_boot_rows();
    display_speed_save(DISPLAY_SPEED_EXTRA_FAST);
    EXPECT_EQ(DISPLAY_SPEED_EXTRA_FAST, display_speed_saved());
    EXPECT_EQ(DISPLAY_SPEED_FAST, display_speed_active());
}

/* ---- the picker ---- */

TEST(the_picker_lists_the_speeds_fastest_first)
{
    EXPECT_STREQ("Extra fast\nFast\nBalanced\nSave memory", display_speed_options());
    EXPECT_EQ(DISPLAY_SPEED_EXTRA_FAST, display_speed_at_option(0));
    EXPECT_EQ(DISPLAY_SPEED_FAST, display_speed_at_option(1));
    EXPECT_EQ(DISPLAY_SPEED_BALANCED, display_speed_at_option(2));
    EXPECT_EQ(DISPLAY_SPEED_SAVE_MEMORY, display_speed_at_option(3));
}

TEST(each_line_down_the_picker_asks_for_fewer_rows)
{
    uint16_t rows_above = UINT16_MAX;
    for (uint32_t option = 0; option < DISPLAY_SPEED_COUNT; option++) {
        no_saved_choice();
        display_speed_save(display_speed_at_option(option));
        const uint16_t rows = display_speed_boot_rows();
        EXPECT_TRUE(rows < rows_above);
        rows_above = rows;
    }
}

TEST(every_speed_has_exactly_one_line_in_the_picker)
{
    for (int value = 0; value < DISPLAY_SPEED_COUNT; value++) {
        saved_file(("{\"speed\":" + std::to_string(value) + "}").c_str());
        const display_speed_t speed = display_speed_saved();
        EXPECT_EQ(speed, display_speed_at_option(display_speed_option_of(speed)));
    }
    for (uint32_t option = 0; option < DISPLAY_SPEED_COUNT; option++) {
        EXPECT_EQ(option, (uint32_t)display_speed_option_of(display_speed_at_option(option)));
    }
}

TEST(a_line_that_is_not_in_the_picker_is_fast)
{
    EXPECT_EQ(DISPLAY_SPEED_FAST, display_speed_at_option(DISPLAY_SPEED_COUNT));
    EXPECT_EQ(DISPLAY_SPEED_FAST, display_speed_at_option(0xFFFFu));
}

/* ---- the log line when the draw buffer came out smaller ---- */

TEST(fewer_rows_than_asked_for_goes_in_the_log)
{
    saved_file("{\"speed\":3}");
    display_speed_boot_rows();
    display_speed_boot_granted(42);
    EXPECT_EQ((size_t)1, s_log.size());
    if (s_log.size() == 1) {
        EXPECT_STREQ("display: asked for a 84-row draw buffer in internal RAM, got 42", s_log[0].c_str());
    }
}

TEST(a_draw_buffer_that_fell_back_to_psram_says_so)
{
    saved_file("{\"speed\":0}");
    display_speed_boot_rows();
    display_speed_boot_granted(0);
    EXPECT_EQ((size_t)1, s_log.size());
    if (s_log.size() == 1) {
        EXPECT_STREQ("display: asked for a 68-row draw buffer in internal RAM, got 0 (it is in PSRAM)",
                     s_log[0].c_str());
    }
}

TEST(the_rows_asked_for_are_not_logged)
{
    saved_file("{\"speed\":3}");
    display_speed_boot_rows();
    display_speed_boot_granted(84);
    EXPECT_TRUE(s_log.empty());
}

TEST(save_memory_asks_for_no_rows_and_logs_nothing)
{
    saved_file("{\"speed\":2}");
    display_speed_boot_rows();
    display_speed_boot_granted(0);
    EXPECT_TRUE(s_log.empty());
}

int main(void)
{
    return host_test_run_all();
}

#endif /* DISPLAY_SPEED_HOST_TEST */
