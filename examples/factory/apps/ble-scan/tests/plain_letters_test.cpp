#if defined(LIFECYCLE_HOST_TEST)
#include "apps/ble-scan/domain/plain_letters.h"

#include "tools/host_test.h"

#include <string>

using namespace ble_scan;

static std::string plain(uint32_t code)
{
    return plain_letters(code).text;
}

TEST(ble_plain_letters_are_the_letter_without_its_accent)
{
    EXPECT_EQ(plain(0xC0), "A");
    EXPECT_EQ(plain(0xFC), "u");        /* u with two dots */
    EXPECT_EQ(plain(0xF1), "n");
    EXPECT_EQ(plain(0xFF), "y");
    EXPECT_EQ(plain(0x100), "A");
    EXPECT_EQ(plain(0x105), "a");       /* Polish */
    EXPECT_EQ(plain(0x142), "l");
    EXPECT_EQ(plain(0x17C), "z");
    EXPECT_EQ(plain(0x159), "r");       /* Czech */
    EXPECT_EQ(plain(0x131), "i");       /* Turkish */
    EXPECT_EQ(plain(0x17F), "s");
    EXPECT_EQ(plain(0x21B), "t");       /* Romanian */
}

TEST(ble_plain_letters_can_be_several)
{
    EXPECT_EQ(plain(0xDF), "ss");
    EXPECT_EQ(plain(0x152), "OE");
    EXPECT_EQ(plain(0x20AC), "EUR");
    EXPECT_EQ(plain(0x2026), "...");
    EXPECT_EQ(plain(0x2019), "'");
}

TEST(ble_plain_letters_cover_every_european_letter_and_are_ascii)
{
    for (uint32_t code = 0; code < 0x3000; code++) {
        const std::string text = plain(code);
        if (code >= 0xC0 && code < 0x180) EXPECT_FALSE(text.empty());
        for (const char c : text) EXPECT_TRUE(c > ' ' && c <= '~');
        EXPECT_FALSE(code >= 0xC0 && text == ".");
    }
}

TEST(ble_plain_letters_do_not_exist_for_others)
{
    for (const uint32_t code : { 0x0u, 0x41u, 0xA1u, 0xBFu, 0x180u, 0x416u, 0x1F600u, 0xFFFFFFFFu }) EXPECT_EQ(plain(code), "");
}
#endif
