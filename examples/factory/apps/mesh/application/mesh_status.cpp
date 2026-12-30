#include "mesh_status.h"

#include <cstdio>

namespace mesh {

static const char *fixed_text(RadioState state)
{
    switch (state) {
    case RadioState::Refused: return "The LoRa radio did not start. Restart the watch and try again.";
    case RadioState::Broken: return "The LoRa radio stopped. Close this app and open it again.";
    case RadioState::WaitingToSend: return "Waiting for a free moment...";
    case RadioState::OnAir: return "Sending...";
    case RadioState::HasUsedItsTime: return "Sent as much as is allowed in an hour. It goes on by itself.";
    case RadioState::Listening:
    case RadioState::Silent: break;
    }
    return nullptr;
}

void write_status(RadioState state, const RadioPlan &plan, const char *channel_name, StatusText &text)
{
    if (const char *const fixed = fixed_text(state)) {
        snprintf(text, sizeof(text), "%s", fixed);
        return;
    }
    snprintf(text, sizeof(text), "%s on %.11s, %u.%03u MHz", state == RadioState::Silent ? "Silent" : "Listening", channel_name,
             static_cast<unsigned>(plan.frequency_khz / 1000), static_cast<unsigned>(plan.frequency_khz % 1000));
}

bool is_problem(RadioState state)
{
    return state == RadioState::Refused || state == RadioState::Broken;
}

}   // namespace mesh
