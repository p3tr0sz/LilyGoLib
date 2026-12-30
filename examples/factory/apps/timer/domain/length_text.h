/**
 * @file  length_text.h
 * @brief A length in the few words that fit on a round button.
 */
#pragma once

#include <cstdint>

namespace timer {

typedef char LengthText[24];

/* "5\nmin", with two units "1 h\n30 min", with all three "1:05:10". Nothing for 0. */
void write_length(uint32_t seconds, LengthText &out);
/* The same on one line: "5 min", "1 h 30 min". */
void write_length_on_one_line(uint32_t seconds, LengthText &out);

}   // namespace timer
