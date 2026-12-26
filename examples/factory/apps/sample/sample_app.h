/**
 * @file  sample_app.h
 * @brief The sample app: the smallest app that uses the whole app contract. Only in the simulator and
 *        not in the app list; web_tool_sample_app_dev.cpp opens it for the tests.
 */
#pragma once

#include "application/sample_probe.h"
#include "core/app/app_description.h"

/* `create` calls create_sample() with a probe; `resources` are what the app holds while it is open. */
AppDescription sample_app(AppInstance (*create)(const AppContext &), const app_resource_t *const *resources);

AppInstance create_sample(const AppContext &context, sample::SampleProbe &probe);
