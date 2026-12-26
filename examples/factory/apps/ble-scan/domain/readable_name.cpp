#include "readable_name.h"

#include "plain_letters.h"
#include "utf8.h"

#include <algorithm>
#include <iterator>

namespace ble_scan {

struct Range {
    uint32_t first, last;
};

template <size_t COUNT> static bool is_in(const Range (&ranges)[COUNT], uint32_t code)
{
    return std::any_of(std::begin(ranges), std::end(ranges),
                       [code](const Range &range) { return code >= range.first && code <= range.last; });
}

/* Accents that belong to the letter before, the direction of writing, and what joins or colours emoji. */
static constexpr Range INVISIBLE[] = { { 0xAD, 0xAD },     { 0x300, 0x36F },     { 0x200B, 0x200F }, { 0x202A, 0x202E },
                                       { 0x2060, 0x206F }, { 0xFE00, 0xFE0F },   { 0xFEFF, 0xFEFF }, { 0x1F3FB, 0x1F3FF },
                                       { 0xE0000, 0xE01EF } };
static constexpr Range SPACES[] = { { 0x01, 0x1F },     { 0x7F, 0xA0 },     { 0x2000, 0x200A }, { 0x2028, 0x2029 },
                                    { 0x202F, 0x202F }, { 0x205F, 0x205F }, { 0x3000, 0x3000 } };
/* RANGE and EXTRA of tools/gen_latin_fonts.py. */
static constexpr Range LATIN[] = { { 0xA1, 0x17F },     { 0x2013, 0x2014 }, { 0x2018, 0x201A },
                                   { 0x201C, 0x201E },  { 0x2026, 0x2026 }, { 0x20AC, 0x20AC } };

static bool is_letter_or_digit(uint32_t code)
{
    return (code >= '0' && code <= '9') || (code >= 'A' && code <= 'Z') || (code >= 'a' && code <= 'z')
           || (code >= 0xC0 && code <= 0x17F && code != 0xD7 && code != 0xF7) || (code >= 0x218 && code <= 0x21B);
}

namespace {

class NameWriter {
public:
    NameWriter(Letters letters, NameText &name) : letters_(letters), name_(name) {}

    /* false: there is no room for it. */
    bool add(const Utf8Letter &letter, std::string_view bytes)
    {
        const uint32_t code = letter.code;
        if (letter.form != Utf8Letter::Form::Whole) return add_unknown();
        if (is_in(INVISIBLE, code)) return true;
        if (is_in(SPACES, code)) return !length_ || name_[length_ - 1] == ' ' || put(" ");
        is_readable_ |= is_letter_or_digit(code);
        if (code < 0x7F || (letters_ == Letters::Latin && is_in(LATIN, code))) return put(bytes);
        const PlainLetters plain = plain_letters(code);
        return plain.text[0] ? put(plain.text) : add_unknown();
    }

    void finish()
    {
        while (length_ && name_[length_ - 1] == ' ') length_--;
        name_[is_readable_ ? length_ : 0] = 0;
    }

private:
    bool put(std::string_view text)
    {
        if (length_ + text.size() > LONGEST_NAME) return false;
        length_ += text.copy(name_ + length_, text.size());
        is_after_unknown_ = false;
        return true;
    }

    bool add_unknown()
    {
        if (is_after_unknown_) return true;
        const bool has_room = put("?");
        is_after_unknown_ = true;
        return has_room;
    }

    const Letters letters_;
    NameText &name_;
    size_t length_ = 0;
    bool is_readable_ = false;
    bool is_after_unknown_ = false;
};

}   // namespace

void write_readable_name(std::string_view advertised, Letters letters, NameText &name)
{
    NameWriter writer(letters, name);
    std::string_view rest = advertised.substr(0, advertised.find('\0'));
    while (!rest.empty()) {
        const Utf8Letter letter = first_letter(rest);
        if (letter.form == Utf8Letter::Form::CutOff || !writer.add(letter, rest.substr(0, letter.size))) break;
        rest.remove_prefix(letter.size);
    }
    writer.finish();
}

}   // namespace ble_scan
