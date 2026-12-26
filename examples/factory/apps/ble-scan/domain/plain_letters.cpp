#include "plain_letters.h"

#include <cstddef>

namespace ble_scan {

struct Spelling {
    uint32_t code;
    PlainLetters letters;
};

/* What takes more than one letter, and what is not in the table below. */
static constexpr Spelling SPELLINGS[] = {
    { 0xC6, { "AE" } },   { 0xDE, { "Th" } },    { 0xDF, { "ss" } },   { 0xE6, { "ae" } },   { 0xFE, { "th" } },
    { 0x132, { "IJ" } },  { 0x133, { "ij" } },   { 0x152, { "OE" } },  { 0x153, { "oe" } },
    { 0xA9, { "(C)" } },  { 0xAE, { "(R)" } },   { 0xB0, { "o" } },    { 0xB2, { "2" } },    { 0xB3, { "3" } },
    { 0xB4, { "'" } },    { 0xB7, { "-" } },     { 0xB9, { "1" } },    { 0xAB, { "\"" } },   { 0xBB, { "\"" } },
    { 0x218, { "S" } },   { 0x219, { "s" } },    { 0x21A, { "T" } },   { 0x21B, { "t" } },   /* Romanian */
    { 0x2010, { "-" } },  { 0x2011, { "-" } },   { 0x2012, { "-" } },  { 0x2013, { "-" } },  { 0x2014, { "-" } },
    { 0x2018, { "'" } },  { 0x2019, { "'" } },   { 0x201A, { "'" } },  { 0x201C, { "\"" } }, { 0x201D, { "\"" } },
    { 0x201E, { "\"" } }, { 0x2022, { "-" } },   { 0x2026, { "..." } }, { 0x20AC, { "EUR" } }, { 0x2122, { "TM" } },
};

/* From 0xC0 to 0x17F; a dot: see above. */
static constexpr uint32_t FIRST = 0xC0;
static constexpr char BASE_LETTERS[] =
    "AAAAAA.CEEEEIIIIDNOOOOOxOUUUUY..aaaaaa.ceeeeiiiidnooooo/ouuuuy.y"
    "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIi..JjKkkLlLlLlL"
    "lLlNnNnNnnNnOoOoOo..RrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";
static_assert(sizeof(BASE_LETTERS) - 1 == 0x180 - FIRST, "one for each");

PlainLetters plain_letters(uint32_t code)
{
    for (const Spelling &spelling : SPELLINGS) {
        if (spelling.code == code) return spelling.letters;
    }
    if (code < FIRST || code - FIRST >= sizeof(BASE_LETTERS) - 1) return {};
    return { { BASE_LETTERS[code - FIRST] } };
}

}   // namespace ble_scan
