/**
 * @file  memory_routes.cpp
 * @brief GET /api/memory (memory_routes.h).
 */
#include "memory_routes.h"

#if FACTORY_WEB

#include "../application/current_memory.h"
#include "../application/memory_report.h"
#include "core/memory/memory_room.h"

#include <new>

static void answer_busy(web_req_t *r)
{
    web_resp_error(r, 503, "busy", "not enough memory for the report; try again");
}

static void get_memory(web_req_t *r)
{
    MemorySnapshot memory;
    bool copied = false;
    if (!tools_on_ui(r, [&] { copied = current_memory(memory); })) return;
    if (!copied || !memory_has_room_for(MemoryKind::kAny, kMemoryReportRoom)) return answer_busy(r);
    try {
        web_resp_json(r, 200, memory_report_json(memory));
    } catch (const std::bad_alloc &) {
        answer_busy(r);            /* another task was faster */
    }
}

static bool memory_handle(web_req_t *r)
{
    if (!tools_is(r, "GET", "/api/memory")) return false;
    get_memory(r);
    return true;
}

static const char *const MEMORY_CAPS[] = { "memory", NULL };
const web_tool_t web_tool_memory = { MEMORY_CAPS, memory_handle, NULL, NULL, NULL };

#endif /* FACTORY_WEB */
