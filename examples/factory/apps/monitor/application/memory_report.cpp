/**
 * @file  memory_report.cpp
 * @brief The memory snapshot as JSON (memory_report.h).
 */
#include "memory_report.h"

#include <algorithm>
#include <cstdio>

namespace {

std::string quoted(const char *text)
{
    std::string out = "\"";
    for (const char *c = text; *c; c++) {
        const unsigned char byte = (unsigned char)*c;
        if (byte < 0x20) {
            char escaped[8];
            snprintf(escaped, sizeof(escaped), "\\u%04x", byte);
            out += escaped;
            continue;
        }
        if (byte == '"' || byte == '\\') out += '\\';
        out += *c;
    }
    return out + "\"";
}

/* ,"key":value */
void add(std::string &json, const char *key, const std::string &value)
{
    if (json.back() != '{') json += ',';
    json += '"';
    json += key;
    json += "\":";
    json += value;
}

std::string failure_json(const MemoryFailure &failure)
{
    std::string json = "{";
    add(json, "size", std::to_string(failure.allocation.size));
    add(json, "caps", std::to_string(failure.allocation.caps));
    add(json, "function", quoted(failure.allocation.function));
    add(json, "task", quoted(failure.allocation.task));
    add(json, "app", quoted(failure.app));
    add(json, "uptime_ms", std::to_string(failure.allocation.uptime_ms));
    add(json, "free", std::to_string(failure.ram.free));
    add(json, "largest", std::to_string(failure.ram.largest));
    return json + "}";
}

/* [item,item,...] */
template <typename Items, typename ToJson> std::string list_json(const Items &items, ToJson to_json)
{
    std::string json = "[";
    for (const auto &item : items) {
        if (json.size() > 1) json += ',';
        json += to_json(item);
    }
    return json + "]";
}

std::string history_json(const std::vector<RamSample> &history)
{
    std::string json = "{";
    add(json, "every_s", std::to_string(RamHistory::kSampleEverySeconds));
    add(json, "at_s", list_json(history, [](const RamSample &s) { return std::to_string(s.at_s); }));
    add(json, "free_kb", list_json(history, [](const RamSample &s) { return std::to_string(s.free / 1024); }));
    add(json, "largest_kb", list_json(history, [](const RamSample &s) { return std::to_string(s.largest / 1024); }));
    return json + "}";
}

}  // namespace

std::string app_ram_json(const AppRamRow &app)
{
    std::string json = "{";
    add(json, "app", quoted(app.app));
    add(json, "opens", std::to_string(app.opens));
    add(json, "refusals", std::to_string(app.refusals));
    add(json, "failures", std::to_string(app.failures));
    add(json, "counted", std::to_string(app.counted));
    add(json, "last_free", std::to_string(app.last_free));
    add(json, "worst_free", std::to_string(app.worst_free));
    add(json, "last_largest", std::to_string(app.last_largest));
    add(json, "worst_largest", std::to_string(app.worst_largest));
    return json + "}";
}

std::string memory_report_json(const MemorySnapshot &memory)
{
    std::vector<AppRamRow> apps = memory.apps;
    std::sort(apps.begin(), apps.end(), [](const AppRamRow &a, const AppRamRow &b) {
        return a.worst_free != b.worst_free ? a.worst_free < b.worst_free : a.worst_largest < b.worst_largest;
    });
    std::string json = "{";
    add(json, "uptime_s", std::to_string(memory.uptime_s));
    add(json, "free", std::to_string(memory.now.free));
    add(json, "largest", std::to_string(memory.now.largest));
    add(json, "failures", list_json(memory.failures, failure_json));
    add(json, "dropped", std::to_string(memory.dropped));
    add(json, "apps", list_json(apps, app_ram_json));
    add(json, "history", history_json(memory.history));
    return json + "}";
}
