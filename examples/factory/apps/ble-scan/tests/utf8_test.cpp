#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  utf8_test.cpp
 * @brief The first letter of any bytes at all.
 */
#include "apps/ble-scan/domain/utf8.h"

#include "tools/host_test.h"

#include <string>
#include <vector>

using namespace ble_scan;

/* On the heap in exactly its size, so the address sanitizer sees one read too many. */
static Utf8Letter first_of(std::string_view text)
{
    const std::vector<char> bytes(text.begin(), text.end());
    return first_letter({ bytes.data(), bytes.size() });
}

static bool is_whole(std::string_view text, uint32_t code)
{
    const Utf8Letter letter = first_of(text);
    return letter.form == Utf8Letter::Form::Whole && letter.code == code && letter.size == text.size();
}

static bool has_form(std::string_view text, Utf8Letter::Form form)
{
    const Utf8Letter letter = first_of(text);
    return letter.form == form && letter.size == 1 && letter.code == 0;
}

TEST(ble_utf8_reads_the_first_and_the_last_letter_of_every_size)
{
    EXPECT_TRUE(is_whole(std::string_view("\0", 1), 0));
    EXPECT_TRUE(is_whole("\x7F", 0x7F));
    EXPECT_TRUE(is_whole("\xC2\x80", 0x80));
    EXPECT_TRUE(is_whole("\xDF\xBF", 0x7FF));
    EXPECT_TRUE(is_whole("\xE0\xA0\x80", 0x800));
    EXPECT_TRUE(is_whole("\xED\x9F\xBF", 0xD7FF));
    EXPECT_TRUE(is_whole("\xEE\x80\x80", 0xE000));
    EXPECT_TRUE(is_whole("\xEF\xBF\xBF", 0xFFFF));
    EXPECT_TRUE(is_whole("\xF0\x90\x80\x80", 0x10000));
    EXPECT_TRUE(is_whole("\xF4\x8F\xBF\xBF", 0x10FFFF));
    EXPECT_EQ(first_of("ab").size, 1);
}

TEST(ble_utf8_refuses_what_is_no_letter)
{
    for (const char *text : { "\x80", "\xBF", "\xC0\xAF", "\xC1\xBF", "\xC3z", "\xE2\x82z", "\xE0\x9F\xBF", "\xED\xA0\x80",
                              "\xED\xBF\xBF", "\xF0\x8F\xBF\xBF", "\xF4\x90\x80\x80", "\xF5\x80\x80\x80", "\xFE", "\xFF" }) {
        EXPECT_TRUE(has_form(text, Utf8Letter::Form::Broken));
    }
}

TEST(ble_utf8_tells_a_letter_that_is_cut_off_from_a_broken_one)
{
    for (const char *text : { "\xC3", "\xE2", "\xE2\x82", "\xF0", "\xF0\x9F", "\xF0\x9F\x98" }) {
        EXPECT_TRUE(has_form(text, Utf8Letter::Form::CutOff));
    }
}
#endif
