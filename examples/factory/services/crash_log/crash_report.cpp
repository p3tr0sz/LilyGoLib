#include "crash_report.h"

#include <cinttypes>
#include <cstdio>

namespace {

template <typename... Values> std::string line(const char *format, Values... values)
{
    char text[160];
    snprintf(text, sizeof(text), format, values...);
    return std::string(text) + "\n";
}

std::string described(const CrashCircumstances &then)
{
    return line("before: battery %d %%, internal RAM %" PRIu32 " KB free (largest piece %" PRIu32 " KB), Mesh %s",
                then.battery_percent, then.free_internal_bytes / 1024, then.largest_internal_bytes / 1024,
                then.is_mesh_listening ? "listening" : "off");
}

/* The times count back from the last step. */
std::string described(const std::vector<CrashStep> &steps)
{
    std::string text = "last steps, in ms:\n";
    for (const CrashStep &step : steps) text += line("  %10" PRId32 "  %s", static_cast<int32_t>(step.at_ms - steps.back().at_ms), step.what);
    return text;
}

std::string described(const CrashSummary &summary)
{
    std::string text = line("build: %s", summary.build.c_str());
    text += line("task: %s, cause %" PRIu32 ", address 0x%08" PRIx32, summary.task.c_str(), summary.cause, summary.wrong_address);
    text += "code:";
    for (const uint32_t address : summary.code_addresses) {
        char number[16];
        snprintf(number, sizeof(number), " 0x%08" PRIx32, address);
        text += number;
    }
    return text + "\n";
}

}   // namespace

std::string crash_report(const LastRestart &restart, const FormerTrail &trail, const std::optional<CrashSummary> &summary,
                         const std::string &dump_file)
{
    std::string text = "== found at the start of " + restart.now + "\n";
    if (restart.was_crash) {
        text += "restart: " + restart.reason + ", app: " + (restart.app.empty() ? "none" : restart.app) + "\n";
        if (trail.circumstances) text += described(*trail.circumstances);
        if (!trail.steps.empty()) text += described(trail.steps);
        if (!trail.doing.empty()) text += "main loop: " + trail.doing + "\n";
    } else {
        text += "a dump of an earlier crash; this start was " + restart.reason + "\n";
    }
    if (summary) text += described(*summary);
    return text + "dump: " + (dump_file.empty() ? "none" : dump_file) + "\n";
}
