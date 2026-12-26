/**
 * @file  memory_words.cpp
 * @brief What the memory page says (memory_words.h).
 */
#include "memory_words.h"

#include "core/memory/bluetooth_need.h"

static_assert(kBluetoothLargestBlock == 20 * 1024, "memory_words::kBluetooth says 20 KB");

namespace memory_words {

namespace {

constexpr uint32_t kMinute = 60, kHour = 60 * kMinute, kDay = 24 * kHour;
/* The page's clock stands still between two looks at it, so a failure can seem to come a little later than now. */
constexpr uint32_t kClockBehindMs = 60 * 1000;

/* 1.5 KB, 57 KB: a decimal below 10, unless it is 0; always rounded down. */
std::string in_unit(uint32_t bytes, uint32_t unit, const char *name)
{
    std::string text = std::to_string(bytes / unit);
    const uint32_t tenths = (uint32_t)((uint64_t)bytes % unit * 10 / unit);
    if (bytes / unit < 10 && tenths > 0) text += '.' + std::to_string(tenths);
    return text + ' ' + name;
}

std::string counted(uint32_t count, const char *one, const char *many)
{
    return std::to_string(count) + ' ' + (count == 1 ? one : many);
}

}  // namespace

std::string amount(uint32_t bytes)
{
    if (bytes < 1024) return std::to_string(bytes) + " B";
    if (bytes < 1024 * 1024) return in_unit(bytes, 1024, "KB");
    return in_unit(bytes, 1024 * 1024, "MB");
}

std::string change(int32_t bytes)
{
    if (bytes == 0) return "0 B";
    const uint32_t size = bytes < 0 ? 0u - (uint32_t)bytes : (uint32_t)bytes;     /* -INT32_MIN fits too */
    return (bytes < 0 ? '-' : '+') + amount(size);
}

std::string age(uint32_t seconds)
{
    if (seconds < kMinute) return "just now";
    if (seconds < kHour) return std::to_string(seconds / kMinute) + " min ago";
    if (seconds < kDay) return std::to_string(seconds / kHour) + " h ago";
    return counted(seconds / kDay, "day", "days") + " ago";
}

std::string graph_start(const MemoryGraph &graph)
{
    return std::to_string(graph.hours) + " h ago";
}

std::string lowest(const MemoryGraph &graph)
{
    if (graph.lowest.is_gap()) return kNoHistory;
    return "Lowest: " + std::to_string(graph.lowest.free_kb) + " KB, " +
           std::to_string(graph.lowest.largest_kb) + " KB in one piece";
}

uint32_t failure_age_s(uint32_t uptime_s, uint32_t failure_uptime_ms)
{
    const uint32_t now_ms = (uint32_t)((uint64_t)uptime_s * 1000);
    if (failure_uptime_ms - now_ms <= kClockBehindMs) return 0;
    return (now_ms - failure_uptime_ms) / 1000;
}

std::string failure_title(const MemoryFailure &failure)
{
    const char *task = failure.allocation.task;
    const std::string size = amount((uint32_t)failure.allocation.size);
    const bool named = task[0] && task[0] != '(';                   /* "(none)": not in a task */
    return named ? size + " for " + task : size;
}

std::string failure_detail(const MemoryFailure &failure, uint32_t uptime_s)
{
    const std::string where = failure.app[0] ? std::string(failure.app) + " open" : "no app open";
    return where + ", " + age(failure_age_s(uptime_s, failure.allocation.uptime_ms));
}

std::string not_recorded(uint32_t dropped)
{
    return dropped == 0 ? "" : std::to_string(dropped) + " more " + (dropped == 1 ? "was" : "were") + " not recorded.";
}

std::string app_change(const AppRamRow &app)
{
    return app.counted == 0 ? "-" : change(app.worst_free);
}

std::string app_detail(const AppRamRow &app)
{
    const std::string opens = counted(app.opens, "open", "opens");
    if (app.counted == 0) return opens + ", not measured yet";
    return app.worst_largest == 0 ? opens : "largest piece " + change(app.worst_largest) + ", " + opens;
}

}  // namespace memory_words
