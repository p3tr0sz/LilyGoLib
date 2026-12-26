/**
 * @file  plain_letters.h
 * @brief Letters of European languages in ASCII, for fonts without accents.
 */
#pragma once

#include <cstdint>

namespace ble_scan {

struct PlainLetters {
    char text[4];
};

/* "u" for a u with two dots, "ss" for a sharp s, "'" for a printer's apostrophe; "": nothing in ASCII comes close. */
PlainLetters plain_letters(uint32_t code);

}   // namespace ble_scan
