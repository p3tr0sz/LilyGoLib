#include "saved_crash.h"

#include "crash_files.h"
#include "crash_report.h"

namespace {

bool has_ended_the_last_start(const FormerTrail &trail)
{
    return !trail.steps.empty() && std::string(trail.steps.back().what) == SAVING_STEP;
}

}   // namespace

bool save_crash(const LastRestart &restart, const FormerTrail &trail, CrashDump &dump)
{
    if (has_ended_the_last_start(trail)) dump.forget();
    const bool has_dump = dump.size() > 0;
    if (!restart.was_crash && !has_dump) return true;
    const CrashFiles files(restart.roots);
    const std::string dump_file = files.keep(dump);
    const std::optional<CrashSummary> summary = has_dump ? dump.summary() : std::nullopt;
    const bool is_told = files.add_to_log(crash_report(restart, trail, summary, dump_file));
    if (!dump_file.empty()) dump.forget();
    return is_told && (!has_dump || !dump_file.empty());
}
