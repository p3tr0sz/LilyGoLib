#include "utf8.h"

namespace ble_scan {

/* From the first byte alone; 0: no letter starts with it. */
static uint8_t size_from(uint8_t first)
{
    if (first < 0x80) return 1;
    if (first >= 0xC2 && first <= 0xDF) return 2;
    if (first >= 0xE0 && first <= 0xEF) return 3;
    if (first >= 0xF0 && first <= 0xF4) return 4;
    return 0;
}

/* Not longer than needed, not half of a UTF-16 pair, and not past the last letter there is. */
static bool is_allowed(uint32_t code, uint8_t size)
{
    if (size == 3) return code >= 0x800 && (code < 0xD800 || code > 0xDFFF);
    if (size == 4) return code >= 0x10000 && code <= 0x10FFFF;
    return true;
}

Utf8Letter first_letter(std::string_view text)
{
    constexpr Utf8Letter BROKEN = { Utf8Letter::Form::Broken, 1, 0 };
    const uint8_t first = static_cast<uint8_t>(text[0]);
    const uint8_t size = size_from(first);
    if (size == 0) return BROKEN;
    if (size == 1) return { Utf8Letter::Form::Whole, 1, first };
    uint32_t code = first & (0xFF >> (size + 1));
    for (size_t i = 1; i < size; i++) {
        if (i == text.size()) return { Utf8Letter::Form::CutOff, 1, 0 };
        const uint8_t next = static_cast<uint8_t>(text[i]);
        if ((next & 0xC0) != 0x80) return BROKEN;
        code = code << 6 | (next & 0x3F);
    }
    return is_allowed(code, size) ? Utf8Letter{ Utf8Letter::Form::Whole, size, code } : BROKEN;
}

}   // namespace ble_scan
