#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  kept_until_restart_test.cpp
 * @brief Host tests for what apps remember until the watch restarts.
 */
#include "tools/host_test.h"

#include "core/memory/tests/allocation_control.h"
#include "services/kept_until_restart/kept_until_restart.h"

#include <string>

namespace {

struct Options {
    bool is_loud = true;
    int volume = 5;
};

struct Largest {
    uint8_t bytes[KeptValues::MOST_BYTES] = {};
};

}   // namespace

TEST(kept_values_give_back_what_was_kept_last)
{
    KeptValues values;
    int out = 0;
    for (int in : { 7, 8 }) EXPECT_TRUE(values.keep("ble-scan", &in, sizeof(in)));
    EXPECT_TRUE(values.read("ble-scan", &out, sizeof(out)));
    EXPECT_EQ(out, 8);
}

TEST(kept_values_of_two_apps_are_apart)
{
    KeptValues values;
    const int one = 1, two = 2;
    values.keep("one", &one, sizeof(one));
    values.keep("two", &two, sizeof(two));
    int out = 0;
    EXPECT_TRUE(values.read("one", &out, sizeof(out)));
    EXPECT_EQ(out, 1);
    EXPECT_FALSE(values.read("on", &out, sizeof(out)));
}

TEST(kept_values_leave_the_defaults_when_there_is_nothing_or_another_size)
{
    KeptValues values;
    int out = 5;
    EXPECT_FALSE(values.read("ble-scan", &out, sizeof(out)));
    const char small = 1;
    values.keep("ble-scan", &small, sizeof(small));
    EXPECT_FALSE(values.read("ble-scan", &out, sizeof(out)));
    EXPECT_EQ(out, 5);
    const int in = 6;
    EXPECT_TRUE(values.keep("ble-scan", &in, sizeof(in)));
    EXPECT_TRUE(values.read("ble-scan", &out, sizeof(out)));
    EXPECT_EQ(out, 6);
}

TEST(kept_values_refuse_what_is_too_large_and_keep_the_old_one)
{
    KeptValues values;
    const int in = 3;
    values.keep("ble-scan", &in, sizeof(in));
    const char large[KeptValues::MOST_BYTES + 1] = {};
    EXPECT_FALSE(values.keep("ble-scan", large, sizeof(large)));
    int out = 0;
    EXPECT_TRUE(values.read("ble-scan", &out, sizeof(out)));
    EXPECT_EQ(out, 3);
    EXPECT_TRUE(values.keep("ble-scan", large, KeptValues::MOST_BYTES));
}

TEST(kept_values_refuse_an_id_that_is_missing_or_too_long)
{
    KeptValues values;
    const int in = 3;
    int out = 0;
    const std::string longest(KeptValues::LONGEST_ID, 'a');
    EXPECT_TRUE(values.keep(longest.c_str(), &in, sizeof(in)));
    EXPECT_TRUE(values.read(longest.c_str(), &out, sizeof(out)));
    EXPECT_FALSE(values.keep((longest + "a").c_str(), &in, sizeof(in)));
    EXPECT_FALSE(values.keep("", &in, sizeof(in)));
    EXPECT_FALSE(values.keep(nullptr, &in, sizeof(in)));
    EXPECT_FALSE(values.read(nullptr, &out, sizeof(out)));
    EXPECT_FALSE(values.keep("a", nullptr, 4));
}

TEST(kept_values_without_memory_keep_nothing_new_but_change_what_is_there)
{
    KeptValues values;
    int in = 1, out = 0;
    values.keep("known", &in, sizeof(in));
    bool kept_new, kept_known;
    in = 2;
    {
        NoMemory no_memory;
        kept_new = values.keep("new", &in, sizeof(in));
        kept_known = values.keep("known", &in, sizeof(in));
    }
    EXPECT_FALSE(kept_new);
    EXPECT_FALSE(values.read("new", &out, sizeof(out)));
    EXPECT_TRUE(kept_known);
    EXPECT_TRUE(values.read("known", &out, sizeof(out)));
    EXPECT_EQ(out, 2);
}

TEST(kept_until_restart_works_with_any_plain_struct)
{
    EXPECT_EQ(kept_until_restart("test-app", Options()).volume, 5);
    EXPECT_TRUE(keep_until_restart("test-app", Options{ false, 9 }));
    const Options options = kept_until_restart("test-app", Options());
    EXPECT_FALSE(options.is_loud);
    EXPECT_EQ(options.volume, 9);
    EXPECT_TRUE(keep_until_restart("test-app", Largest()));
    EXPECT_EQ(kept_until_restart("test-app", Options()).volume, 5);
}
#endif
