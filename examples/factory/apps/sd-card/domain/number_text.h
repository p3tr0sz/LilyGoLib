/**
 * @file  number_text.h
 * @brief What is measured on a card, as a person reads it.
 */
#pragma once

#include <array>
#include <cstdint>

namespace sd_card {

typedef std::array<char, 24> NumberText;

NumberText speed_text(uint32_t hz);                     /* "4 MHz", "2.5 MHz", "400 kHz" */
NumberText size_text(uint64_t bytes);                   /* "29.7 GB", and below one "512 MB" */
NumberText rate_text(uint32_t bytes_per_second);        /* "996.1 KB/s" */

}   // namespace sd_card
