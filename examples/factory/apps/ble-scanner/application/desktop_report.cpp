#include "desktop_report.h"

#include <cstdio>
#include <string_view>

namespace ble_scanner {

static const char *const REPLACEMENT = "\xEF\xBF\xBD";

/* Bytes of the character `text` starts with; 0: they are not valid UTF-8. The second byte rules out characters
 * written longer than needed, surrogates, and those past the last one. */
static size_t character_size(std::string_view text)
{
    const auto byte = [&](size_t i) { return i < text.size() ? static_cast<uint8_t>(text[i]) : 0; };
    const auto follows = [&](size_t i) { return (byte(i) & 0xC0) == 0x80; };
    const uint8_t first = byte(0), second = byte(1);
    if (first < 0x80) return 1;
    if (first >= 0xC2 && first <= 0xDF) return follows(1) ? 2 : 0;
    if (first >= 0xE0 && first <= 0xEF) {
        const bool is_allowed = !(first == 0xE0 && second < 0xA0) && !(first == 0xED && second > 0x9F);
        return is_allowed && follows(1) && follows(2) ? 3 : 0;
    }
    if (first >= 0xF0 && first <= 0xF4) {
        const bool is_allowed = !(first == 0xF0 && second < 0x90) && !(first == 0xF4 && second > 0x8F);
        return is_allowed && follows(1) && follows(2) && follows(3) ? 4 : 0;
    }
    return 0;
}

static void add_ascii(std::string &json, char c)
{
    switch (c) {
    case '"':  json += "\\\""; return;
    case '\\': json += "\\\\"; return;
    case '\n': json += "\\n"; return;
    case '\r': json += "\\r"; return;
    case '\t': json += "\\t"; return;
    default:   break;
    }
    if (c >= 0x20) {
        json += c;
        return;
    }
    char escaped[8];
    snprintf(escaped, sizeof(escaped), "\\u%04x", static_cast<unsigned>(c));
    json += escaped;
}

/* Ends at a 0, with which some devices fill up their names. */
static std::string quoted(const std::string &text)
{
    std::string_view rest = text.c_str();
    std::string json = "\"";
    while (!rest.empty()) {
        const size_t size = character_size(rest);
        if (size == 1) add_ascii(json, rest[0]);
        else if (size == 0) json += REPLACEMENT;
        else json += rest.substr(0, size);
        rest.remove_prefix(size ? size : 1);
    }
    return json + "\"";
}

static std::string device_json(const DesktopDevice &device)
{
    std::string json = "{\"addr\":" + quoted(device.address) + ",\"name\":" + quoted(device.name)
                       + ",\"rssi\":" + std::to_string(device.rssi)
                       + ",\"connectable\":" + (device.is_connectable ? "true" : "false")
                       + ",\"mfr\":" + quoted(device.maker_data) + ",\"services\":[";
    for (size_t i = 0; i < device.services.size(); i++) json += (i ? "," : "") + quoted(device.services[i]);
    return json + "]}";
}

std::string desktop_report(const DesktopResult &result)
{
    std::string json = std::string("{\"scanning\":") + (result.is_scanning ? "true" : "false")
                       + ",\"ts\":" + (result.ended_at ? std::to_string(result.ended_at) : "null") + ",\"devices\":[";
    for (size_t i = 0; i < result.devices.size(); i++) json += (i ? "," : "") + device_json(result.devices[i]);
    return json + "]}";
}

}   // namespace ble_scanner
