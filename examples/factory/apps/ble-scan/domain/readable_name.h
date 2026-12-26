/**
 * @file  readable_name.h
 * @brief A device's name as this board can show it. Anybody nearby can send any bytes as a name.
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace ble_scan {

/* What the board's fonts have. */
enum class Letters : uint8_t {
    Ascii,      /* LVGL's own fonts, and the titles of the pages on every board */
    Latin,      /* also U+00A0 to U+017F: the watch, tools/gen_latin_fonts.py */
};

constexpr size_t LONGEST_NAME = 63;             /* in bytes */
typedef char NameText[LONGEST_NAME + 1];

/* Always valid UTF-8 that ends with a whole letter, without control characters.
 *  - A letter the fonts do not have is written in ASCII if possible, or else as "?", one for several in a row: Cyrillic,
 *    emoji, and bytes that are no letter at all.
 *  - Marks that cannot be seen are left out, and a line break is a space.
 *  - It ends at a 0, with which some devices fill up their names.
 *  - "" when a person could read nothing in it: no letter or digit is left. */
void write_readable_name(std::string_view advertised, Letters letters, NameText &name);

}   // namespace ble_scan
