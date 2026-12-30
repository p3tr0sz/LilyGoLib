/**
 * @file  channel_wait.h
 * @brief How long a node waits before it listens whether the channel is free, so that two of them that want to talk after the same
 *        packet do not do it at the same moment.
 */
#pragma once

#include "radio_plan.h"

#include <cstdint>

namespace mesh {

/* Longer, on average twice as long, each time the channel was busy, up to a limit. `random`: any number. */
uint32_t wait_before_sending_ms(const Modem &modem, uint32_t times_busy, uint32_t random);

}   // namespace mesh
