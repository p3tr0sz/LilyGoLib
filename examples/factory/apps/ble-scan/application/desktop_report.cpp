#include "desktop_report.h"

#include "apps/ble-scan/domain/utf8.h"

#include <cstdio>
#include <string_view>

namespace ble_scan {

static const char *const REPLACEMENT = "\xEF\xBF\xBD";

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
        const Utf8Letter letter = first_letter(rest);
        if (letter.form != Utf8Letter::Form::Whole) json += REPLACEMENT;
        else if (letter.size == 1) add_ascii(json, rest[0]);
        else json += rest.substr(0, letter.size);
        rest.remove_prefix(letter.size);
    }
    return json + "\"";
}

static std::string device_json(const DesktopBluetoothDevice &device)
{
    std::string json = "{\"addr\":" + quoted(device.address) + ",\"name\":" + quoted(device.name)
                       + ",\"rssi\":" + std::to_string(device.rssi)
                       + ",\"connectable\":" + (device.is_connectable ? "true" : "false")
                       + ",\"mfr\":" + quoted(device.maker_data) + ",\"services\":[";
    for (size_t i = 0; i < device.services.size(); i++) json += (i ? "," : "") + quoted(device.services[i]);
    return json + "]}";
}

static const char *outcome_json(DesktopScanOutcome outcome)
{
    switch (outcome) {
    case DesktopScanOutcome::None:     break;
    case DesktopScanOutcome::Complete: return "\"complete\"";
    case DesktopScanOutcome::Stopped:  return "\"stopped\"";
    case DesktopScanOutcome::Failed:   return "\"failed\"";
    }
    return "null";
}

std::string desktop_report(const DesktopScanResult &result)
{
    std::string json = std::string("{\"scanning\":") + (result.is_scanning ? "true" : "false")
                       + ",\"outcome\":" + outcome_json(result.outcome)
                       + ",\"ts\":" + (result.ended_at ? std::to_string(result.ended_at) : "null") + ",\"devices\":[";
    for (size_t i = 0; i < result.devices.size(); i++) json += (i ? "," : "") + device_json(result.devices[i]);
    return json + "]}";
}

}   // namespace ble_scan
