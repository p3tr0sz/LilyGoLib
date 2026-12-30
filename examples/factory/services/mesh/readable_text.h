/**
 * @file  readable_text.h
 * @brief Text from the radio made safe to show: whole UTF-8 letters on one line, nothing else.
 */
#pragma once

#include <cstddef>
#include <string_view>

namespace mesh {

/* Copies what fits with the 0 at the end, and never half a letter. Bytes that are no UTF-8 become '?', control characters a
 * space. `size` is at least 1. */
void copy_readable(std::string_view text, char *to, size_t size);

/* How many bytes the letter takes with which `text` begins. 0: that is none. */
size_t letter_length(std::string_view text);

}   // namespace mesh
