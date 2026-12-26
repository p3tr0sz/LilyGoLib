/**
 * @file  utf8.h
 * @brief Text from strangers, letter by letter.
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace ble_scan {

struct Utf8Letter {
    enum class Form : uint8_t {
        Whole,
        Broken,         /* no letter starts with this byte, or it is written in a forbidden way */
        CutOff,         /* the text ends in the middle of it */
    };

    Form form;
    uint8_t size;       /* bytes; 1 when it is not whole */
    uint32_t code;      /* 0 when it is not whole */
};

/* `text` is not empty. */
Utf8Letter first_letter(std::string_view text);

}   // namespace ble_scan
