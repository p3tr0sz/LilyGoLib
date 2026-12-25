/**
 * @file  memory_routes.h
 * @brief GET /api/memory: failed allocations, what each app leaves of RAM, and the last 24 hours
 *        (docs/web-api.md, "Memory").
 */
#pragma once

#include "web_tools.h"

#if FACTORY_WEB
extern const web_tool_t web_tool_memory;
#endif
