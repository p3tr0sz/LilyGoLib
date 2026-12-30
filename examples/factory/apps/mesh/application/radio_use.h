/**
 * @file  radio_use.h
 * @brief What must not begin again each time the app is opened: how long this watch has sent within the hour, and when it last said its
 *        name. Kept until the watch restarts; how long it sent before that nobody knows.
 */
#pragma once

#include "apps/mesh/domain/duty_cycle.h"
#include "services/kept_until_restart/kept_until_restart.h"

namespace mesh {

struct RadioUse {
    DutyCycle duty_cycle;
    uint32_t said_name_at_ms = 0;
    bool has_said_name = false;
};

RadioUse kept_radio_use(const KeptValues &kept);
void keep_radio_use(KeptValues &kept, const RadioUse &use);

}   // namespace mesh
