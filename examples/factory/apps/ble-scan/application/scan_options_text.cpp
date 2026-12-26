#include "scan_options_text.h"

namespace ble_scan {

static constexpr std::string_view ACTIVE = "active", NAMED_ONLY = "named_only", AUTO_REFRESH = "auto_refresh",
                                  EVERY_S = "every_s";
static constexpr std::string_view SPACE = " \t\r\n";
static constexpr ScanEvery INTERVALS[] = { ScanEvery::Seconds15, ScanEvery::Seconds30, ScanEvery::Seconds60 };

/* Where the string that starts at `at` ends, behind its quote; npos: it is cut off. */
static size_t end_of_string(std::string_view text, size_t at)
{
    for (size_t i = at + 1; i < text.size(); i++) {
        if (text[i] == '\\') i++;
        else if (text[i] == '"') return i + 1;
    }
    return std::string_view::npos;
}

/* What stands behind the colon at or after `at`; "": no colon, or the value may be cut off. */
static std::string_view word_behind_colon(std::string_view text, size_t at)
{
    at = text.find_first_not_of(SPACE, at);
    if (at == std::string_view::npos || text[at] != ':') return {};
    at = text.find_first_not_of(SPACE, at + 1);
    if (at == std::string_view::npos) return {};
    const size_t end = text.find_first_of(" \t\r\n,}", at);
    return end == std::string_view::npos ? std::string_view() : text.substr(at, end - at);
}

/* The number or word that belongs to `key` in the outermost object; "": there is none. */
static std::string_view value_of(std::string_view text, std::string_view key)
{
    int depth = 0;
    for (size_t at = 0; at < text.size(); at++) {
        const char c = text[at];
        if (c == '{' || c == '[') depth++;
        if (c == '}' || c == ']') depth--;
        if (c != '"') continue;
        const size_t end = end_of_string(text, at);
        if (end == std::string_view::npos) return {};
        if (depth == 1 && text.substr(at + 1, end - at - 2) == key) {
            const std::string_view value = word_behind_colon(text, end);
            if (!value.empty()) return value;
        }
        at = end - 1;
    }
    return {};
}

static void read_switch(std::string_view text, std::string_view key, bool &option)
{
    const std::string_view value = value_of(text, key);
    if (value == "true") option = true;
    if (value == "false") option = false;
}

static std::string seconds(ScanEvery every)
{
    return std::to_string(interval_ms(every) / 1000);
}

ScanOptions read_scan_options(std::string_view text)
{
    ScanOptions options;
    read_switch(text, ACTIVE, options.is_active);
    read_switch(text, NAMED_ONLY, options.is_named_only);
    read_switch(text, AUTO_REFRESH, options.is_auto_refresh);
    const std::string_view every = value_of(text, EVERY_S);
    for (const ScanEvery interval : INTERVALS) {
        if (every == seconds(interval)) options.every = interval;
    }
    return options;
}

static std::string entry(std::string_view key, const std::string &value)
{
    return '"' + std::string(key) + "\":" + value;
}

std::string write_scan_options(const ScanOptions &options)
{
    const auto word = [](bool is_on) { return std::string(is_on ? "true" : "false"); };
    return '{' + entry(ACTIVE, word(options.is_active)) + ',' + entry(NAMED_ONLY, word(options.is_named_only)) + ','
           + entry(AUTO_REFRESH, word(options.is_auto_refresh)) + ',' + entry(EVERY_S, seconds(options.every)) + "}\n";
}

}   // namespace ble_scan
