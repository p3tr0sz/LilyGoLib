/**
 * @file  mesh_status.h
 * @brief The one line that says what the radio is doing.
 */
#pragma once

#include "apps/mesh/domain/radio_plan.h"

namespace mesh {

/* Silent: it listens too, and answers nobody. */
enum class RadioState : uint8_t { Refused, Listening, Silent, WaitingToSend, OnAir, HasUsedItsTime, Broken };

typedef char StatusText[80];

/* `channel_name`: at most 11 bytes, as everywhere in the mesh. */
void write_status(RadioState state, const RadioPlan &plan, const char *channel_name, StatusText &text);
bool is_problem(RadioState state);

}   // namespace mesh
