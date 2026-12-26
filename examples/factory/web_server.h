/**
 * @file      web_server.h
 * @brief     Web desktop server: web API v1 (docs/web-api.md) for the T-Watch Ultra.
 *
 * The same code runs on the watch (esp_http_server) and in the desktop simulator
 * (a small POSIX server on localhost:8080). Everything is behind FACTORY_WEB.
 */
#pragma once

#include "hal_interface.h"
#include "lifecycle/app_resource.h"

#if FACTORY_WEB

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* First of all, once the serial port works: takes the memory for the log (GET /api/logs), which misses the lines
 * before. Without that memory everything works but the log, and serial says so. */
void web_log_begin(void);

/* Before setupGui(): creates the input device the browser drives. Pages hook swipe-back on
 * the pointer devices that exist when they are built, so it must exist before the first page. */
void web_server_init(void);

/* Start the server (idempotent). Call from the UI thread after the GUI is set up. */
bool web_server_start(void);
/* The same, without reading the SD card's free space up front (slow on a large card). */
bool web_server_start_quick(void);
/* false: a request is still running or must not be cut (web_requests.h), or the server's thread does not let go; the
 * server goes on, and `error` says why. The UI stands still meanwhile, for 0.1 to 0.6 s on the Mac. It waits for the
 * server for 2.3 s at most (web_stop_times.h); the ends of mDNS and httpd_stop() come on top. UI thread. */
bool web_server_stop(resource_error_t *error);
bool web_server_running(void);

/* The network side alone, for when Wi-Fi pauses (the Wi-Fi gate, lifecycle/resources/). Down
 * stops the transport (the HTTP server and the desktop's socket), mDNS and the watch's own access
 * point; everything else keeps running: the tools and their timer (automation rules still fire),
 * the paired browsers and the PIN. While it is down the monitor raises no access point and the
 * idle-off clock stands still; a server started meanwhile stays off the network. Up brings the
 * transport back and restarts the idle-off clock; false when it did not start (still down, the
 * next up tries again). Both do nothing when already in that state. A server that does not stop
 * runs on for nobody and keeps its memory, so whoever can still refuse takes the link down with
 * web_server_try_link_down(): false, and `error` says why, when a request must not be cut or the
 * server does not stop; it answers again then. UI thread, with the limits of web_server_stop(). */
void web_server_link_down(void);
bool web_server_try_link_down(resource_error_t *error);
bool web_server_link_up(void);

/* The 6-digit pairing PIN, regenerated at every start. */
const char *web_server_pin(void);

/* Publish one event to the connected desktop: d_json is a JSON object ("{...}") or NULL for {}.
 * Thread-safe. */
void web_events_publish(const char *topic, const char *d_json);

/* In-process event tap (headless automation — docs/automation-rule-engine.md).
 * Every web_events_publish() also dispatches to the sinks registered here, regardless of whether
 * a desktop WebSocket is connected. Closing that drop is what lets rules run with nothing attached.
 * The sink is invoked on the publishing thread (any thread, possibly the UI thread): it MUST be
 * cheap and non-blocking and MUST NOT call back into web_events_publish — it should only enqueue the
 * (topic, d_json) for later processing on the UI tick. Register once at startup; no unsubscribe. */
typedef void (*web_event_sink_t)(const char *topic, const char *d_json, void *user);
void web_events_subscribe(web_event_sink_t cb, void *user);
void web_events_dispatch_local(const char *topic, const char *d_json);

/* Whether the server starts at boot (saved on the flash). Off by default on the watch,
 * on in the simulator. Turning it on or off also starts or stops the server; when it cannot
 * stop (web_server_stop) it stays on, now and at boot. UI thread. */
bool web_server_enabled(void);
void web_server_turn_on(void);
bool web_server_turn_off(resource_error_t *error);

/* Pairing works only while the watch shows the PIN (Settings > Web desktop). Opening the
 * window makes a new PIN. UI thread. */
void web_server_set_pairing(bool open);

/* True while a desktop is connected or a request came in the last minute: the watch must
 * not light-sleep then, or Wi-Fi drops (the screen may still go dark). */
bool web_server_keep_awake(void);

typedef struct {
    bool running;
    bool desktop_connected;
    bool pairing_open;
    char pin[7];
    char ip[16];
    char host[24];              /* "watch.local" */
    bool ap_active;             /* the watch's own Wi-Fi network is on */
    char ap_ssid[33];
    char ap_pass[24];
    unsigned sessions;          /* paired browsers */
    char desktop[40];           /* "0.1.0", "Downloading 40%", "Not installed" */
} web_status_t;

/* A snapshot for the watch's Web page. UI thread. */
void web_server_status(web_status_t *out);

/* Forget every paired browser. */
void web_server_forget_browsers(void);

#ifdef __cplusplus
}

#if defined(ARDUINO) && FACTORY_HAS_NFC
/* The NFC reader's callback (hal_interface.cpp) passes each read here, for the desktop's NFC tool. */
void web_server_nfc_reader_event(LilyGoNfcEvent event, const LilyGoNfcReaderResult &result);
#endif
#endif

#endif /* FACTORY_WEB */
