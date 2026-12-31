#include "crash_trail.h"

#include <algorithm>
#include <cstring>

namespace {

constexpr uint32_t MARK = 0x5452414c;       /* another one when CrashTrailMemory changes: new firmware finds that of the old */

template <size_t SIZE> void keep_text(char (&to)[SIZE], const char *from)
{
    strncpy(to, from ? from : "", SIZE - 1);
    to[SIZE - 1] = '\0';
}

/* Only what a line of the log can hold. */
template <size_t SIZE> void make_readable(char (&text)[SIZE])
{
    text[SIZE - 1] = '\0';
    std::replace_if(text, text + strlen(text), [](char c) { return c < ' ' || c > '~'; }, '?');
}

FormerTrail taken_out(CrashTrailMemory &memory)
{
    FormerTrail former;
    if (memory.mark != MARK) return former;
    const uint32_t steps = CrashTrailMemory::STEPS, kept = std::min(memory.count, steps);
    for (uint32_t i = memory.count - kept; i != memory.count; i++) {
        former.steps.push_back(memory.steps[i % steps]);
        make_readable(former.steps.back().what);
    }
    make_readable(memory.doing);
    former.doing = memory.doing;
    if (memory.has_circumstances) former.circumstances = memory.circumstances;
    return former;
}

}   // namespace

CrashTrail::CrashTrail(CrashTrailMemory &memory) : memory_(memory), former_(taken_out(memory))
{
    memset(static_cast<void *>(&memory_), 0, sizeof(memory_));
    memory_.mark = MARK;
}

void CrashTrail::step(const char *what, uint32_t now_ms)
{
    CrashStep &step = memory_.steps[memory_.count % CrashTrailMemory::STEPS];
    step.at_ms = now_ms;
    keep_text(step.what, what);
    memory_.count++;
}

void CrashTrail::doing(const char *what)
{
    keep_text(memory_.doing, what);
}

void CrashTrail::circumstances(const CrashCircumstances &now)
{
    memory_.circumstances = now;
    memory_.has_circumstances = true;
}
