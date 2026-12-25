/**
 * @file      web_tool_system.cpp
 * @brief     Monitor, logs and notifications (docs/web-api.md, "Monitor", "Notifications").
 */
#include "web_tools.h"

#if FACTORY_WEB

#include "lifecycle/boot_marks.h"
#include "core/log/line_ring.h"
#include "core/memory/memory_probe.h"
#include "psram_static.h"
#include "services/notifications/notifications.h"
#include "web_server.h"
#include "web_log_sd.h"
#include <string.h>
#include <stdlib.h>
#include <vector>

/* ---------------------------------------------------------------- logs */

/* Room for LineRing::kMostLines lines of 80 bytes. Lines are 45 to 50 bytes on average, nine in ten under 80; those
 * of an app that opens or closes on the watch are 60 to 80. A run of longer ones (at most 159 on the watch) pushes
 * out the oldest lines before there are 200. */
static constexpr size_t LOG_TEXT_BYTES = LineRing::kMostLines * 80;

static LineRing s_log(tools_now_ms);

/* PSRAM or nothing: in internal RAM the log would take what it is meant to save. */
static void *log_block(size_t bytes)
{
#ifdef ARDUINO
    return heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
#else
    return malloc(bytes);
#endif
}

void web_log_begin(void)
{
    static constexpr size_t bytes = LineRing::block_bytes(LOG_TEXT_BYTES);
    void *const block = log_block(bytes);       /* kept for good */
    if (!s_log.begin(block, bytes)) web_plat_log("[web] no PSRAM for the log: going on without it");
}

void web_log_add(const char *line)
{
    if (!line) line = "";
    s_log.add(line, strlen(line));
}

/* Calls use(line) for each line of the range that is still there. The log is not locked meanwhile. */
template <typename Use>
static void for_each_line(const LogRange &range, Use use)
{
    LogLine line;
    for (uint32_t i = 0; i < range.count; i++) {
        if (s_log.read(range.first + i, line)) use(line);
    }
}

/* The last n console lines, oldest first, one per line — for the Terminal `logs` command. */
void web_log_tail(int n, std::string &out)
{
    const LogRange lines = s_log.tail(n > 0 ? (uint32_t)n : 0);
    for_each_line(lines, [&](const LogLine &line) { out.append(line.text, line.length) += '\n'; });
    if (lines.count == 0) out += "(no log lines yet)\n";
}

/* Mirror log lines not yet on the SD card to the persistent log file (web_log_sd.cpp), so a
 * crash reboot keeps the lines that explain it (this RAM ring is lost across the reboot).
 * s_log_sd_n is the last line already written. UI thread; no-op without a card. */
static uint32_t s_log_sd_n = 0;
static void log_flush_to_sd(void)
{
    const LogRange lines = s_log.after(s_log_sd_n);
    std::string batch;
    for_each_line(lines, [&](const LogLine &line) {
        batch += tools_int(line.ms) + "  ";
        batch.append(line.text, line.length) += '\n';
    });
    s_log_sd_n = lines.last();
    if (!batch.empty()) web_log_sd_write(batch);
}

static void get_logs(web_req_t *r)
{
    char b[24];
    unsigned long after = 0;
    if (web_query_get(r, "after", b, sizeof(b))) after = strtoul(b, NULL, 10);
    const LogRange lines = s_log.after(after < UINT32_MAX ? (uint32_t)after : UINT32_MAX);
    std::string j = "{\"lines\":[";
    bool first = true;
    for_each_line(lines, [&](const LogLine &line) {
        if (!first) j += ",";
        first = false;
        j += "{\"n\":" + tools_int(line.number) + ",\"ms\":" + tools_int(line.ms) + ",\"text\":";
        web_json_str(j, line.text);
        j += "}";
    });
    web_resp_json(r, 200, j + "],\"next\":" + tools_int(lines.last()) + "}");
}

/* ---------------------------------------------------------------- monitor */

static void get_monitor(web_req_t *r)
{
    web_dev_info_t d;
    web_hw_monitor_t m;
    internal_ram_t ram;
    web_ui_call([&] {
        web_plat_dev_info(&d);
        web_hw_monitor(&m);
        ram = internal_ram_now();
    });
    /* Task stack headroom: FreeRTOS introspection, no UI round-trip needed. */
    std::vector<web_hw_task_t> tasks;
    web_hw_task_stacks(tasks);
    std::string j = "{\"uptime_s\":" + tools_int(tools_now_ms() / 1000) + ",\"cpu_mhz\":" + tools_int(m.cpu_mhz) + ",\"app\":";
    web_json_str(j, tools_current_app());
    j += ",\"battery\":{\"percent\":" + tools_int(d.percent) + ",\"charging\":" + (d.charging ? "true" : "false") +
         ",\"mv\":" + tools_int(d.mv) + ",\"ma\":" + (m.has_ma ? tools_int(m.ma) : "null") +
         ",\"temp_c\":" + (m.has_temp ? tools_num(m.temp_c, 1) : "null") +
         ",\"vbus_mv\":" + (m.has_vbus ? tools_int(m.vbus_mv) : "null") + "}";
    j += ",\"mem\":{\"heap_free\":" + tools_int(d.heap_free) + ",\"heap_min\":" + tools_int(m.heap_min) +
         ",\"heap_total\":" + tools_int(m.heap_total) + ",\"psram_free\":" + tools_int(d.psram_free) +
         ",\"psram_total\":" + tools_int(m.psram_total) +
         ",\"heap_internal_free\":" + tools_int(ram.free) +
         ",\"heap_internal_largest\":" + tools_int(ram.largest) +
         ",\"psram_static_fallback\":" + tools_int((long long)psram_static_fallback_bytes()) + "}";
    /* Why the watch last restarted, so a crash on the next device run is visible from the web
     * desktop and not only on the face (logs are RAM-only and lost across the reboot). */
    char crash_app[32];
    bool crashed = hw_last_crash(crash_app, sizeof(crash_app));
    j += ",\"reset\":{\"reason\":";
    web_json_str(j, hw_reset_reason());
    j += ",\"crashed\":";
    j += crashed ? "true" : "false";
    j += ",\"crashed_app\":";
    web_json_str(j, crash_app);
    j += "}";                           /* close "reset" */
    j += ",\"tasks\":[";                 /* per-task stack headroom (bytes never used) */
    for (size_t i = 0; i < tasks.size(); i++) {
        if (i) j += ",";
        j += "{\"name\":";
        web_json_str(j, tasks[i].name);
        j += ",\"stack_free\":" + tools_int(tasks[i].stack_free) + "}";
    }
    j += "]";                            /* close "tasks" */
    web_workers_t workers;
    web_workers_count(&workers);
    j += ",\"workers\":{\"running\":" + tools_int(workers.running) + ",\"waiting\":" + tools_int(workers.waiting) +
         ",\"max\":" + tools_int(workers.max) + "}";
    const boot_mark_t *marks = NULL;
    const size_t mark_count = boot_marks(&marks);
    j += ",\"boot\":[";                 /* internal RAM after each step of start-up */
    for (size_t i = 0; i < mark_count; i++) {
        if (i) j += ",";
        j += "{\"step\":";
        web_json_str(j, marks[i].step);
        j += ",\"ms\":" + tools_int(marks[i].ms) + ",\"free\":" + tools_int(marks[i].ram.free) +
             ",\"largest\":" + tools_int(marks[i].ram.largest) + "}";
    }
    j += "]}";                           /* close "boot" and the root */
    web_resp_json(r, 200, j);
}

static bool monitor_handle(web_req_t *r)
{
    if (tools_is(r, "GET", "/api/monitor")) return get_monitor(r), true;
    if (tools_is(r, "GET", "/api/logs")) return get_logs(r), true;
    return false;
}

/* Flush the log to the SD card once a second, and again when the server stops, so a crash
 * reboot keeps the recent lines. */
static void monitor_second(uint32_t now_ms) { (void)now_ms; log_flush_to_sd(); }
static void monitor_stop(void) { log_flush_to_sd(); }

static const char *const MONITOR_CAPS[] = { "monitor", NULL };
const web_tool_t web_tool_monitor = { MONITOR_CAPS, monitor_handle, NULL, monitor_second, monitor_stop };

/* ---------------------------------------------------------------- notifications */

namespace {

class WebDesktop final : public NotificationDesktop {
public:
    std::string to_json(const Notification &n) override
    {
        std::string j = "{\"id\":";
        web_json_str(j, n.id.c_str());
        j += ",\"title\":";
        web_json_str(j, n.title.c_str());
        j += ",\"body\":";
        web_json_str(j, n.body.c_str());
        j += ",\"level\":";
        web_json_str(j, n.level.c_str());
        return j + ",\"ts\":" + tools_int(n.ts) + "}";
    }
    void publish(const Notification &n, const std::string &json) override
    {
        web_plat_log("[web] notification: %s", n.title.c_str());
        web_events_publish("notify", json.c_str());
    }
};

}  // namespace

static WebDesktop s_desktop;
static Notifications s_notifications(s_desktop);

/* UI thread. */
static void show_note(const Notification &n)
{
    const int level = n.level == "alert" ? 2 : n.level == "warn" ? 1 : 0;
    web_hw_notify(n.title.c_str(), n.body.c_str(), level, n.vibrate);
}

static void show_note_on_ui_thread(const Notification &n)
{
    web_ui_call([&] { show_note(n); });
}

/* Check a POST /api/notify body into n. Answers 400 and returns false when it is wrong. */
static bool parse_note(web_req_t *r, const std::string &body, Notification &n)
{
    if (!web_json_get_str(body, "title", n.title) || n.title.empty() || n.title.size() > 64) {
        web_resp_error(r, 400, "bad_request", "title: 1-64 bytes");
        return false;
    }
    if (web_json_has(body, "body") && (!web_json_get_str(body, "body", n.body) || n.body.size() > 512)) {
        web_resp_error(r, 400, "bad_request", "body: up to 512 bytes");
        return false;
    }
    n.level = "info";
    if (web_json_has(body, "level") &&
            (!web_json_get_str(body, "level", n.level) || (n.level != "info" && n.level != "warn" && n.level != "alert"))) {
        web_resp_error(r, 400, "bad_request", "level: info, warn or alert");
        return false;
    }
    if (web_json_has(body, "id") && (!web_json_get_str(body, "id", n.id) || n.id.empty() || n.id.size() > 32)) {
        web_resp_error(r, 400, "bad_request", "id: 1-32 bytes");
        return false;
    }
    if (web_json_has(body, "vibrate") && !web_json_get_bool(body, "vibrate", &n.vibrate)) {
        web_resp_error(r, 400, "bad_request", "vibrate");
        return false;
    }
    return true;
}

void web_notify_raise(const std::string &title, const std::string &body, const std::string &level,
                      bool vibrate, bool on_ui_thread)
{
    if (title.empty()) return;
    Notification n;
    n.title = title.size() > 64 ? title.substr(0, 64) : title;
    n.body = body.size() > 512 ? body.substr(0, 512) : body;
    n.level = (level == "warn" || level == "alert") ? level : "info";
    n.ts = tools_epoch();
    n.vibrate = vibrate;
    s_notifications.raise(n, on_ui_thread ? show_note : show_note_on_ui_thread);
}

static void post_notify(web_req_t *r)
{
    std::string body;
    Notification n;
    if (!tools_read_json(r, body, 4096) || !parse_note(r, body, n)) return;
    n.ts = tools_epoch();
    const std::string id = s_notifications.raise(n, show_note_on_ui_thread);
    std::string extra = "\"id\":";
    web_json_str(extra, id.c_str());
    web_resp_ok(r, extra.c_str());
}

static void get_notify(web_req_t *r)
{
    web_resp_json(r, 200, "{\"items\":" + s_notifications.list_json() + "}");
}

static bool notify_handle(web_req_t *r)
{
    if (tools_is(r, "POST", "/api/notify")) return post_notify(r), true;
    if (tools_is(r, "GET", "/api/notify")) return get_notify(r), true;
    return false;
}

static const char *const NOTIFY_CAPS[] = { "notify", NULL };
const web_tool_t web_tool_notify = { NOTIFY_CAPS, notify_handle, NULL, NULL, NULL };

#endif /* FACTORY_WEB */
