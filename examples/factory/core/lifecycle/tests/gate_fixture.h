/**
 * @file  gate_fixture.h
 * @brief A resource_gate around a fake runner ("R" in the call log), with a clean call log and
 *        lifecycle log, for the resource_gate host tests.
 */
#pragma once

#include "lifecycle_fakes.h"
#include "fake_platform.h"

#include "core/lifecycle/resource_gate.h"

struct gated_fake {
    fake_resource_t runner;
    resource_gate_t gate;
    resource_error_t error;

    gated_fake()
    {
        fake_init(&runner, "R");
        gate = RESOURCE_GATE_INIT(&runner.resource);
        error = {};
        fake_calls_clear();
        test_platform_clear_log();
    }
};
