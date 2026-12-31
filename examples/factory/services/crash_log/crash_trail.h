/**
 * @file  crash_trail.h
 * @brief The last steps of the watch (crash_log.h) in memory that a restart leaves alone.
 */
#pragma once

#include "crash_log.h"

#include <cstddef>
#include <optional>

struct CrashStep {
    uint32_t at_ms;
    char what[32];
};

/* No constructor: it must be found as the last run left it. After the watch was without power it holds anything. */
struct CrashTrailMemory {
    static constexpr size_t STEPS = 16;
    uint32_t mark;
    uint32_t count;             /* of all steps so far; the next one goes to count % STEPS */
    CrashStep steps[STEPS];
    char doing[16];
    bool has_circumstances;
    CrashCircumstances circumstances;
};

struct FormerTrail {
    std::vector<CrashStep> steps;       /* oldest first */
    std::string doing;
    std::optional<CrashCircumstances> circumstances;
};

class CrashTrail {
public:
    /* Takes out what the last run left, and begins anew. */
    explicit CrashTrail(CrashTrailMemory &memory);

    const FormerTrail &former() const { return former_; }

    void step(const char *what, uint32_t now_ms);
    void doing(const char *what);
    void circumstances(const CrashCircumstances &now);

private:
    CrashTrailMemory &memory_;
    FormerTrail former_;
};
