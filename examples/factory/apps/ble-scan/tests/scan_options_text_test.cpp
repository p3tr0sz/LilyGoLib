#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  scan_options_text_test.cpp
 * @brief The text of the options file, damaged and unknown ones above all: a person can edit it on the card.
 */
#include "apps/ble-scan/application/scan_options_text.h"

#include "tools/host_test.h"

#include <vector>

using namespace ble_scan;

/* On the heap in exactly its size, so the address sanitizer sees one read too many. */
static ScanOptions read(const std::string &text)
{
    const std::vector<char> bytes(text.begin(), text.end());
    return read_scan_options({ bytes.data(), bytes.size() });
}

static bool is_default(const std::string &text)
{
    return read(text) == ScanOptions();
}

TEST(ble_options_text_is_what_the_file_holds)
{
    EXPECT_EQ(write_scan_options(ScanOptions()),
              "{\"active\":true,\"named_only\":true,\"auto_refresh\":true,\"every_s\":30}\n");
}

TEST(ble_options_text_brings_back_every_choice)
{
    for (int i = 0; i < 24; i++) {
        ScanOptions options;
        options.is_active = i & 1;
        options.is_named_only = i & 2;
        options.is_auto_refresh = i & 4;
        options.every = static_cast<ScanEvery>(i / 8);
        EXPECT_TRUE(read(write_scan_options(options)) == options);
    }
}

TEST(ble_options_text_may_be_spaced_and_ordered_as_a_person_likes)
{
    const ScanOptions options = read("\r\n{ \"every_s\" : 15 ,\n\t\"active\" :\tfalse }");
    EXPECT_TRUE(options.every == ScanEvery::Seconds15);
    EXPECT_FALSE(options.is_active);
    EXPECT_TRUE(options.is_named_only);
}

TEST(ble_options_text_without_options_gives_the_defaults)
{
    for (const char *text : { "", " ", "{}", "[]", "null", "{\"active\"}", "active:false", "\"active\":false", "{\"active", "\\",
                              "{\"active\":", "{\"active\": ", "}}}}{{{{", "\"\"\"\"", "{\"\":false}" }) {
        EXPECT_TRUE(is_default(text));
    }
    EXPECT_TRUE(is_default(std::string("\0\0\0\0", 4)));
    EXPECT_TRUE(is_default(std::string(500, '\xFF')));
}

TEST(ble_options_text_that_is_cut_off_anywhere_keeps_what_is_whole)
{
    ScanOptions all;
    all.is_active = all.is_named_only = all.is_auto_refresh = false;
    all.every = ScanEvery::Seconds15;
    const std::string text = write_scan_options(all);
    for (size_t size = 0; size < text.size(); size++) {
        const ScanOptions options = read(text.substr(0, size));
        EXPECT_EQ(options.is_active, size <= text.find(','));
        EXPECT_TRUE(options.every == (size <= text.find('}') ? ScanEvery::Seconds30 : ScanEvery::Seconds15));
    }
}

TEST(ble_options_text_with_an_unknown_value_has_the_default_for_this_one_only)
{
    for (const char *every : { "0", "-15", "45", "150", "1", "15.0", "\"15\"", "99999999999999999999", "null", "[15]" }) {
        const ScanOptions options = read("{\"active\":false,\"every_s\":" + std::string(every) + ",\"named_only\":false}");
        EXPECT_FALSE(options.is_active);
        EXPECT_FALSE(options.is_named_only);
        EXPECT_TRUE(options.every == ScanEvery::Seconds30);
    }
    for (const char *active : { "0", "1", "False", "\"false\"", "falsely", "null", "{\"active\":false}" }) {
        EXPECT_TRUE(read("{\"active\":" + std::string(active) + ",\"every_s\":60}").is_active);
        EXPECT_TRUE(read("{\"active\":" + std::string(active) + ",\"every_s\":60}").every == ScanEvery::Seconds60);
    }
}

TEST(ble_options_text_of_newer_firmware_is_read_as_far_as_it_is_known)
{
    const ScanOptions options = read("{\"version\":2,\"favourites\":[{\"active\":true,\"every_s\":15}],\"note\":\"a \\\"active\\\":true, {\","
                                     "\"look\":{\"named_only\":true},\"active\":false,\"named_only\":false,\"every_s\":60}");
    EXPECT_FALSE(options.is_active);
    EXPECT_FALSE(options.is_named_only);
    EXPECT_TRUE(options.is_auto_refresh);
    EXPECT_TRUE(options.every == ScanEvery::Seconds60);
}
#endif
