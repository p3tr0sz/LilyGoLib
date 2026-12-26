#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  readable_name_test.cpp
 * @brief Names as strangers send them: accents, other alphabets, emoji, broken bytes and too long ones.
 */
#include "apps/ble-scan/domain/readable_name.h"

#include "apps/ble-scan/domain/utf8.h"
#include "tools/host_test.h"

#include <string>
#include <vector>

using namespace ble_scan;

/* From the heap, so the address sanitizer sees one read too many. */
static std::string shown(const std::string &advertised, Letters letters)
{
    const std::vector<char> bytes(advertised.begin(), advertised.end());
    NameText name = "before";
    write_readable_name({ bytes.data(), bytes.size() }, letters, name);
    return name;
}

static std::string on_watch(const std::string &advertised) { return shown(advertised, Letters::Latin); }
static std::string on_board(const std::string &advertised) { return shown(advertised, Letters::Ascii); }

static bool is_valid(std::string_view text)
{
    while (!text.empty()) {
        const Utf8Letter letter = first_letter(text);
        if (letter.form != Utf8Letter::Form::Whole || letter.code < 0x20) return false;
        text.remove_prefix(letter.size);
    }
    return true;
}

TEST(ble_name_in_ascii_stays_as_it_is)
{
    for (const char *name : { "Mi Band 7", "7", " ~x", "T-Watch-4F2A", "a  b", "What??" }) {
        EXPECT_EQ(on_watch(name), name);
        EXPECT_EQ(on_board(name), name);
    }
}

TEST(ble_name_with_accents_keeps_them_on_the_watch_only)
{
    EXPECT_EQ(on_watch("K\xC3\xBC" "che"), "K\xC3\xBC" "che");
    EXPECT_EQ(on_board("K\xC3\xBC" "che"), "Kuche");
    EXPECT_EQ(on_watch("G\xC5\x82o\xC5\x9Bnik \xC5\xBB"), "G\xC5\x82o\xC5\x9Bnik \xC5\xBB");
    EXPECT_EQ(on_board("G\xC5\x82o\xC5\x9Bnik \xC5\xBB"), "Glosnik Z");
    EXPECT_EQ(on_watch("Zo\xC3\xAB\xE2\x80\x99s iPhone"), "Zo\xC3\xAB\xE2\x80\x99s iPhone");
    EXPECT_EQ(on_board("Zo\xC3\xAB\xE2\x80\x99s iPhone"), "Zoe's iPhone");
    EXPECT_EQ(on_watch("\xC3\x89"), "\xC3\x89");                                /* one letter is a name */
    EXPECT_EQ(on_watch("Bra\xC8\x99ov"), "Brasov");                             /* not in the watch's font either */
    EXPECT_EQ(on_watch("Zoe\xCC\x88"), "Zoe");                                  /* the accent as a letter of its own */
}

static std::string utf8(uint32_t code)
{
    if (code < 0x800) return { static_cast<char>(0xC0 | code >> 6), static_cast<char>(0x80 | (code & 0x3F)) };
    return { static_cast<char>(0xE0 | code >> 12), static_cast<char>(0x80 | (code >> 6 & 0x3F)),
             static_cast<char>(0x80 | (code & 0x3F)) };
}

/* Exactly what tools/gen_latin_fonts.py puts into the watch's fonts: one more would be an empty box. */
TEST(ble_name_on_the_watch_keeps_the_letters_of_its_font_and_no_others)
{
    for (const uint32_t code : { 0xA1, 0x17F, 0x2013, 0x2014, 0x2018, 0x2019, 0x201A, 0x201C, 0x201D, 0x201E, 0x2026,
                                 0x20AC }) {
        EXPECT_EQ(on_watch("a" + utf8(code)), "a" + utf8(code));
    }
    for (const uint32_t code : { 0xA0, 0x180, 0x2012, 0x2015, 0x2017, 0x201B, 0x201F, 0x2025, 0x2027, 0x20AB, 0x20AD }) {
        EXPECT_FALSE(on_watch("a" + utf8(code)) == "a" + utf8(code));
    }
}

TEST(ble_name_has_one_question_mark_for_letters_nobody_can_show)
{
    for (const Letters letters : { Letters::Latin, Letters::Ascii }) {
        EXPECT_EQ(shown("\xD0\xA7\xD0\xB0\xD1\x81\xD1\x8B 5", letters), "? 5");                 /* Cyrillic */
        EXPECT_EQ(shown("\xE5\xB0\x8F\xE7\xB1\xB3" "7", letters), "?7");                        /* Chinese */
        EXPECT_EQ(shown("Anna \xF0\x9F\x8E\xA7\xF0\x9F\x8E\xB5", letters), "Anna ?");           /* emoji */
        EXPECT_EQ(shown("Ed \xF0\x9F\x91\xA9\xF0\x9F\x8F\xBD\xE2\x80\x8D\xF0\x9F\x92\xBB!", letters), "Ed ?!");
        EXPECT_EQ(shown("Lamp \xEF\x8A\x93", letters), "Lamp ?");                               /* LVGL's Bluetooth sign */
    }
}

TEST(ble_name_with_broken_bytes_shows_the_rest)
{
    EXPECT_EQ(on_watch("K\xFC" "che"), "K?che");                /* Latin-1, not UTF-8 */
    EXPECT_EQ(on_watch("a\xC0\xAF\xED\xA0\x80" "b"), "a?b");
    EXPECT_EQ(on_watch("a\xC3" "b"), "a?b");
}

TEST(ble_name_that_is_cut_off_in_a_letter_ends_before_it)
{
    EXPECT_EQ(on_watch("Kaf\xC3"), "Kaf");
    EXPECT_EQ(on_watch("Kaf \xF0\x9F\x8E"), "Kaf");
    EXPECT_EQ(on_watch("\xC3"), "");
}

TEST(ble_name_has_no_control_characters_and_no_hidden_ones)
{
    EXPECT_EQ(on_watch("HC-08\r\n"), "HC-08");
    EXPECT_EQ(on_watch("\tMy\r\nLamp\x7F\xC2\x85"), "My Lamp");
    EXPECT_EQ(on_watch("a\x1B[31mb"), "a [31mb");
    EXPECT_EQ(on_watch("My\xC2\xA0Lamp\xE2\x80\xAF"), "My Lamp");
    EXPECT_EQ(on_watch("\xEF\xBB\xBF" "a\xE2\x80\xAE" "b\xC2\xAD" "c\xE2\x81\xA6"), "abc");     /* turns the text round */
}

TEST(ble_name_ends_at_a_zero)
{
    EXPECT_EQ(on_watch(std::string("Lamp\0\0\0", 7)), "Lamp");
    EXPECT_EQ(on_watch(std::string("a\0b", 3)), "a");
    EXPECT_EQ(on_watch(std::string("\0b", 2)), "");
}

TEST(ble_name_without_a_letter_or_digit_is_none)
{
    for (const char *name : { "", " ", "--- ...", "\xFF\xFE", "\x01", "\xD0\xA7\xD0\xB0", "\xF0\x9F\x8E\xA7", "\xC3\x97",
                              "\xE2\x82\xAC", "\xCC\x88" }) {
        EXPECT_EQ(on_watch(name), "");
        EXPECT_EQ(on_board(name), "");
    }
}

TEST(ble_name_that_is_too_long_is_cut_between_two_letters)
{
    EXPECT_EQ(on_watch(std::string(63, 'a')), std::string(63, 'a'));
    EXPECT_EQ(on_watch(std::string(64, 'a')), std::string(63, 'a'));
    EXPECT_EQ(on_watch(std::string(300, 'a') + "\xFF"), std::string(63, 'a'));
    EXPECT_EQ(on_watch(std::string(61, 'a') + "\xC3\xBC"), std::string(61, 'a') + "\xC3\xBC");
    EXPECT_EQ(on_watch(std::string(62, 'a') + "\xC3\xBC"), std::string(62, 'a'));
    EXPECT_EQ(on_watch(std::string(62, 'a') + "\xC3\xBC" "b"), std::string(62, 'a'));           /* nothing after a gap */
    EXPECT_EQ(on_board(std::string(61, 'a') + "\xE2\x82\xAC"), std::string(61, 'a'));           /* EUR */
    EXPECT_EQ(on_board(std::string(62, 'a') + "\xC3\xBC"), std::string(62, 'a') + "u");
}

TEST(ble_name_is_valid_whatever_bytes_come)
{
    uint32_t state = 1;
    for (int round = 0; round < 20000; round++) {
        std::string bytes;
        for (int i = 0; i < 80; i++) {
            state = state * 1103515245 + 12345;
            const uint8_t byte = static_cast<uint8_t>(state >> 16);
            bytes += static_cast<char>(round % 2 ? byte : (i % 2 ? 0x80 | (byte & 0x3F) : 0xC0 | (byte & 0x3F)));
        }
        const std::string watch = on_watch(bytes), board = on_board(bytes);
        if (!is_valid(watch) || !is_valid(board) || watch.size() > LONGEST_NAME || board.size() > LONGEST_NAME) {
            EXPECT_TRUE(false);
            return;
        }
        for (const char c : board) EXPECT_TRUE(c >= ' ' && c <= '~');
    }
}
#endif
