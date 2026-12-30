#include "readable_text.h"

#include <cstdint>
#include <cstring>

namespace mesh {

static constexpr char NO_LETTER[] = "?", BLANK[] = " ";

static uint8_t byte_at(std::string_view text, size_t at) { return static_cast<uint8_t>(text[at]); }

static size_t length_by_first_byte(uint8_t first)
{
    if (first < 0x80) return 1;
    if (first >= 0xC2 && first < 0xE0) return 2;        /* 0xC0 and 0xC1 would be longer than needed */
    if (first >= 0xE0 && first < 0xF0) return 3;
    if (first >= 0xF0 && first < 0xF5) return 4;
    return 0;
}

/* What the second byte of a longer letter may be: not longer than needed, no surrogate, nothing past the last letter. */
static bool is_second_allowed(uint8_t first, uint8_t second)
{
    switch (first) {
    case 0xE0: return second >= 0xA0;
    case 0xED: return second < 0xA0;
    case 0xF0: return second >= 0x90;
    case 0xF4: return second < 0x90;
    default: return true;
    }
}

size_t letter_length(std::string_view text)
{
    if (text.empty()) return 0;
    const uint8_t first = byte_at(text, 0);
    const size_t length = length_by_first_byte(first);
    if (length > text.size()) return 0;
    for (size_t i = 1; i < length; i++) {
        if ((byte_at(text, i) & 0xC0) != 0x80) return 0;
    }
    return length < 2 || is_second_allowed(first, byte_at(text, 1)) ? length : 0;
}

void copy_readable(std::string_view text, char *to, size_t size)
{
    size_t used = 0;
    while (!text.empty()) {
        const size_t length = letter_length(text);
        std::string_view letter = length ? text.substr(0, length) : std::string_view(NO_LETTER);
        if (byte_at(text, 0) < ' ' || text[0] == 0x7F) letter = BLANK;
        if (used + letter.size() >= size) break;
        memcpy(to + used, letter.data(), letter.size());
        used += letter.size();
        text.remove_prefix(length ? length : 1);
    }
    to[used] = '\0';
}

}   // namespace mesh
