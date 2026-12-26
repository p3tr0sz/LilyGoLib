/**
 * @file      web_tool_memory_dev.cpp
 * @brief     Simulator-only test hook for memory tracking (docs/web-api.md, Test hooks): the simulator has no
 *            internal RAM of its own to run out of.
 *
 *            POST /api/_dev/memory {free, largest}        what internal RAM reads from now on, in bytes
 *                                  {psram}                the free PSRAM from now on, in bytes, all in one piece,
 *                                  {psram, psram_largest} or with that much in one piece and the rest in small ones
 *                                  {fail: {size, caps}}   an allocation fails, on a task called "sim-task"
 *                                  {settle_ms}            how long after a close its change is taken
 */
#include "web_tools.h"

#if FACTORY_WEB && !defined(ARDUINO)

#include "services/memory/memory.h"

/* A whole number from 0 to 2^32 - 1. */
static bool read_count(const std::string &json, const char *key, uint32_t &out)
{
    double value = -1;
    if (!web_json_get_num(json, key, &value) || value < 0 || value > (double)UINT32_MAX) return false;
    out = (uint32_t)value;
    return true;
}

static bool set_ram(const std::string &body)
{
    uint32_t free_bytes = 0, largest = 0;
    if (!read_count(body, "free", free_bytes) || !read_count(body, "largest", largest)) return false;
    if (largest > free_bytes) return false;
    memory_tracking::sim_set_ram({ free_bytes, largest });
    return true;
}

static bool set_psram(const std::string &body)
{
    uint32_t free_bytes = 0;
    if (!read_count(body, "psram", free_bytes)) return false;
    uint32_t largest = free_bytes;
    if (web_json_has(body, "psram_largest") && !read_count(body, "psram_largest", largest)) return false;
    if (largest > free_bytes) return false;
    memory_tracking::sim_set_psram(free_bytes, largest);
    return true;
}

static bool fail_allocation(const std::string &body)
{
    std::string fail;
    uint32_t size = 0, caps = 0;
    if (!web_json_raw(body, "fail", fail)) return false;
    if (!read_count(fail, "size", size) || !read_count(fail, "caps", caps)) return false;
    memory_tracking::sim_fail_allocation(size, caps);
    return true;
}

static bool set_settle_ms(const std::string &body)
{
    uint32_t settle_ms = 0;
    if (!read_count(body, "settle_ms", settle_ms)) return false;
    web_ui_run([settle_ms] { memory_tracking::sim_set_settle_ms(settle_ms); });
    return true;
}

bool web_memory_dev_handle(web_req_t *r)
{
    if (!tools_is(r, "POST", "/api/_dev/memory")) return false;
    std::string body;
    if (!tools_read_json(r, body, 512)) return true;
    const bool ram = web_json_has(body, "free") || web_json_has(body, "largest");
    const bool psram = web_json_has(body, "psram") || web_json_has(body, "psram_largest");
    const bool fail = web_json_has(body, "fail");
    const bool settle = web_json_has(body, "settle_ms");
    const bool done = (ram || psram || fail || settle) && (!ram || set_ram(body)) && (!psram || set_psram(body)) &&
                      (!settle || set_settle_ms(body)) && (!fail || fail_allocation(body));
    if (done) web_resp_ok(r);
    else web_resp_error(r, 400, "bad_request", "{free, largest}, {psram, psram_largest?}, {fail: {size, caps}} or {settle_ms}");
    return true;
}

#endif /* FACTORY_WEB && !ARDUINO */
