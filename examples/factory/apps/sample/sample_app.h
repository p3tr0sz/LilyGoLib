/**
 * @file  sample_app.h
 * @brief The sample app's description: the smallest app that uses the whole app contract. Only in the
 *        simulator and not in the app list; web_tool_sample_app_dev.cpp opens it for the tests.
 */
#pragma once

#include "core/app/app_description.h"

/* `note` is told what happens to the app; `resources` are what it holds while it is open. */
AppDescription sample_app(void (*note)(const char *what), const app_resource_t *const *resources);
