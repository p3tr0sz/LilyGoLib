#include "leaving_texts.h"

namespace {

struct NamedWork {
    RunningWork work;
    const char *name;
};
constexpr NamedWork NAMES[] = {
    { RunningWork::Update, "an update" },
    { RunningWork::Transfer, "a file transfer" },
    { RunningWork::Recording, "a recording" },
};

LastWords last_words_of_power_off(PowerOffKind kind)
{
    switch (kind) {
    case PowerOffKind::Shutdown: break;
    case PowerOffKind::ShipMode: return { "Entering ship mode...", 600 };
    case PowerOffKind::DeepSleep: return { "Entering deep sleep...", 600 };
    }
    return { "Powering off...", 1000 };
}

}   // namespace

LastWords last_words(Leaving how, PowerOffKind kind)
{
    switch (how) {
    case Leaving::PowerOff: break;
    case Leaving::Restart: return { "Restarting...", 300 };
    case Leaving::Sleep: return { "Going to sleep...", 500 };
    }
    return last_words_of_power_off(kind);
}

WarningWords warning_words(Leaving how, PowerOffKind kind)
{
    switch (how) {
    case Leaving::PowerOff: break;
    case Leaving::Restart: return { "Restart now?", "Restart anyway" };
    case Leaving::Sleep: return { "Sleep now?", "Sleep anyway" };
    }
    if (kind == PowerOffKind::ShipMode) return { "Ship mode now?", "Ship mode anyway" };
    return { "Power off now?", "Power off anyway" };
}

std::string what_is_cut_off(WorkSet running)
{
    const char *names[sizeof(NAMES) / sizeof(NAMES[0])];
    size_t count = 0;
    for (const NamedWork &named : NAMES) if (running.has(named.work)) names[count++] = named.name;
    std::string text;
    for (size_t i = 0; i < count; i++) {
        if (i > 0) text += i + 1 == count ? " and " : ", ";
        text += names[i];
    }
    if (!text.empty()) text[0] = 'A';           /* every name begins with "a" */
    return text + (count > 1 ? " are" : " is") + " still running and will be cut off.";
}

/* Short lines, or it is wider than a small display. What runs is not named: that would take memory. */
#define WHAT_IS_AT_STAKE "Something is still running\nand will be cut off.\n"
const char *hold_again_text(Leaving how, PowerOffKind kind)
{
    switch (how) {
    case Leaving::PowerOff: break;
    case Leaving::Restart: return WHAT_IS_AT_STAKE "Hold again to restart.";
    case Leaving::Sleep: return WHAT_IS_AT_STAKE "Hold again to sleep.";
    }
    return kind == PowerOffKind::ShipMode ? WHAT_IS_AT_STAKE "Hold again for ship mode." : WHAT_IS_AT_STAKE "Hold again to power off.";
}
#undef WHAT_IS_AT_STAKE

StillOnWords still_on_words(PowerOffKind kind)
{
    if (kind == PowerOffKind::ShipMode) return { "Ship mode unavailable", "Disconnect USB-C, then try again." };
    return { "Still on", "It could not switch off. Try again." };
}
