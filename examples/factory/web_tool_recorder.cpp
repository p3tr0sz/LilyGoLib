/**
 * @file      web_tool_recorder.cpp
 * @brief     Recorder (docs/web-api.md, "Recorder and player").
 *            Writes the microphone straight to <path>.tmp on a worker, then renames it into place: a cut leaves no half
 *            recording. Recorder and Walkie Talkie take the microphone back when they open: the recording ends and is saved.
 *            Mic and Music Eyes do not open while it runs. Requests get 503 busy while an app has the microphone.
 */
#include "web_tools.h"

#if FACTORY_WEB

#include "core/lifecycle/recallable_part.h"
#include "core/lifecycle/watch_parts.h"
#include "core/time/steady_wait.h"
#include "services/power/power.h"

#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <sys/stat.h>
#include <algorithm>
#include <mutex>
#include <atomic>
#include <condition_variable>
#include <thread>

#define RATE            16000
#define SAMPLES_PER_MS  (RATE / 1000)
#define DEFAULT_S       60
#define MAX_S           600
#define WAV_HEADER      44
#define EVENT_MS        250
#define LATE_MS         5000     /* the sound may lose a moment while the watch is busy */

/* These hold no microphone, but nothing is recorded while they play. */
static const char *const PLAYERS[] = { "player", "net-radio", NULL };

/* ---------------------------------------------------------------- state */

enum class recorder_state_t { idle, starting, recording };

struct web_recorder_t {
    std::mutex mx;                      /* guards the fields below, signals cv when it is idle again */
    std::condition_variable cv;
    recorder_state_t state = recorder_state_t::idle;
    bool failed = false;
    std::string path, host;
    uint32_t max_s = DEFAULT_S;
    uint32_t size = 0;
    std::atomic<uint32_t> samples { 0 };
    std::atomic<int> level { 0 };
};
static web_recorder_t s_rec;

static std::string rec_json(void)
{
    std::lock_guard<std::mutex> lk(s_rec.mx);
    const bool active = s_rec.state == recorder_state_t::recording;
    std::string j = std::string("{\"state\":") + (active ? "\"recording\"" : "\"idle\"") + ",\"path\":";
    if (s_rec.path.empty()) j += "null";
    else web_json_str(j, s_rec.path.c_str());
    return j + ",\"elapsed_ms\":" + tools_int(s_rec.samples / SAMPLES_PER_MS) + ",\"max_s\":" + tools_int(s_rec.max_s) +
           ",\"level\":" + tools_int(active ? s_rec.level.load() : 0) + "}";
}

/* false: a recording runs, or another request is starting one. */
static bool reserve(void)
{
    std::lock_guard<std::mutex> lk(s_rec.mx);
    if (s_rec.state != recorder_state_t::idle) return false;
    s_rec.state = recorder_state_t::starting;
    return true;
}

static void set_idle(void)
{
    {
        std::lock_guard<std::mutex> lk(s_rec.mx);
        s_rec.state = recorder_state_t::idle;
    }
    s_rec.cv.notify_all();
}

static void set_recording(const std::string &path, const std::string &host, uint32_t max_s)
{
    std::lock_guard<std::mutex> lk(s_rec.mx);
    s_rec.state = recorder_state_t::recording;
    s_rec.failed = false;
    s_rec.path = path;
    s_rec.host = host;
    s_rec.max_s = max_s;
    s_rec.size = 0;
    s_rec.samples = 0;
    s_rec.level = 0;
}

/* ---------------------------------------------------------------- the microphone */

static void microphone_let_go(void);

/* Open while the worker records. A recording ends by calling it back, whoever ends it. */
static RecallablePart s_microphone(web_hw_mic_close);
static PartHold s_microphone_hold(microphone_part, "the web desktop", microphone_let_go);      /* UI thread */

/* UI thread. The worker may still be writing its file then: an app does not wait for the card. */
static void give_back_microphone(void)
{
    if (s_microphone.is_closed()) s_microphone_hold.give_back();
}

/* UI thread: Recorder or Walkie Talkie opens, or the server stops. It waits for one read of the microphone, which
 * takes 20 ms, 100 ms at most by the driver. If it hangs, the app is refused and the worker gives the part back later. */
static void microphone_let_go(void)
{
    if (!s_microphone_hold.is_held()) return;
    const auto started = std::chrono::steady_clock::now();
    const bool is_closed = s_microphone.take_back(std::chrono::seconds(1));
    const std::chrono::duration<double, std::milli> waited = std::chrono::steady_clock::now() - started;
    web_plat_log("[web] recording ended, the microphone %s after %.2f ms", is_closed ? "is free" : "is still in use",
                 waited.count());
    give_back_microphone();
}

/* UI thread. false: an app has the microphone, or it did not open. */
static bool open_microphone(tools_part_refusal_t *refusal)
{
    if (!tools_part_take(s_microphone_hold, refusal)) return false;
    if (web_hw_mic_open()) {
        s_microphone.opened();
        return true;
    }
    s_microphone_hold.give_back();
    return false;
}

/* ---------------------------------------------------------------- the worker */

static void wav_header(uint8_t *h, uint32_t data_bytes)
{
    auto u32 = [&](int at, uint32_t v) { h[at] = v; h[at + 1] = v >> 8; h[at + 2] = v >> 16; h[at + 3] = v >> 24; };
    auto u16 = [&](int at, uint16_t v) { h[at] = v; h[at + 1] = v >> 8; };
    memcpy(h, "RIFF", 4);
    u32(4, 36 + data_bytes);
    memcpy(h + 8, "WAVEfmt ", 8);
    u32(16, 16);
    u16(20, 1);                         /* PCM */
    u16(22, 1);                         /* mono */
    u32(24, RATE);
    u32(28, RATE * 2);
    u16(32, 2);
    u16(34, 16);
    memcpy(h + 36, "data", 4);
    u32(40, data_bytes);
}

static int peak_level(const int16_t *s, int n)
{
    int peak = 0;
    for (int i = 0; i < n; i++) {
        int a = abs((int)s[i]);
        if (a > peak) peak = a;
    }
    return peak * 100 / 32768;
}

/* Record into an open file until the microphone is called back, the card is full or the time is up, also when the
 * microphone delivers nothing. false on a read or write error. */
static bool record_into(FILE *f, uint32_t max_samples)
{
    int16_t buf[320];
    const uint32_t start = tools_now_ms(), longest_ms = max_samples / SAMPLES_PER_MS + LATE_MS;
    uint32_t last_event = start;
    while (s_rec.samples < max_samples && tools_now_ms() - start < longest_ms) {
        const size_t want = std::min<size_t>(sizeof(buf) / sizeof(buf[0]), max_samples - s_rec.samples);
        int n;
        {
            RecallablePart::Use use(s_microphone);
            if (!use) return true;
            n = web_hw_mic_read(buf, want);
        }
        if (n < 0) return false;
        if (n == 0) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        s_rec.level = peak_level(buf, n);
        web_plat_io_lock();
        size_t written = fwrite(buf, 2, (size_t)n, f);
        web_plat_io_unlock();
        if (written != (size_t)n) return false;     /* card full or removed */
        s_rec.samples += (uint32_t)n;
        if (tools_now_ms() - last_event >= EVENT_MS) {
            last_event = tools_now_ms();
            web_events_publish("recorder", rec_json().c_str());
        }
    }
    return true;
}

static void make_parents(const std::string &host)
{
    web_plat_io_lock();
    for (size_t i = 1; i < host.size(); i++) {
        if (host[i] == '/') mkdir(host.substr(0, i).c_str(), 0775);
    }
    web_plat_io_unlock();
}

/* <host>.tmp in its folder, with room for the header. NULL: the card did not take it. */
static FILE *create_file(const std::string &host)
{
    make_parents(host);
    uint8_t hdr[WAV_HEADER];
    wav_header(hdr, 0);
    web_plat_io_lock();
    FILE *f = fopen((host + ".tmp").c_str(), "wb");
    if (f) fwrite(hdr, 1, sizeof(hdr), f);          /* a full card shows with the first sound */
    web_plat_io_unlock();
    return f;
}

/* Patch the header and move <host>.tmp into place (keep a partial take if it has sound). */
static bool finish_file(FILE *f, const std::string &host, uint32_t bytes, bool keep)
{
    uint8_t hdr[WAV_HEADER];
    wav_header(hdr, bytes);
    std::string tmp = host + ".tmp";
    web_plat_io_lock();
    fseek(f, 0, SEEK_SET);
    bool ok = fwrite(hdr, 1, sizeof(hdr), f) == sizeof(hdr);
    ok = fclose(f) == 0 && ok;
    if (ok && keep) {
        remove(host.c_str());                       /* FAT's rename does not replace */
        ok = rename(tmp.c_str(), host.c_str()) == 0;
    } else {
        remove(tmp.c_str());
        ok = false;
    }
    web_plat_io_unlock();
    return ok;
}

/* arg: the file to write, or NULL when it could not be created. */
static void recorder_task(void *arg)
{
    const PowerStaysOn until_saved(RunningWork::Recording);
    FILE *f = (FILE *)arg;
    std::string host, path;
    uint32_t max_samples;
    {
        std::lock_guard<std::mutex> lk(s_rec.mx);
        host = s_rec.host;
        path = s_rec.path;
        max_samples = s_rec.max_s * RATE;
    }
    const bool ok = f && record_into(f, max_samples);
    s_microphone.call_back();
    web_ui_run(give_back_microphone, 0);        /* 0: the UI thread may be busy, and the file does not wait for it */
    uint32_t bytes = s_rec.samples * 2;
    bool saved = f && finish_file(f, host, bytes, bytes > 0);

    web_plat_log("[web] recording %s: %u ms%s", path.c_str(), (unsigned)(bytes / 2 / SAMPLES_PER_MS),
                 ok ? "" : " (stopped by an error)");
    {
        std::lock_guard<std::mutex> lk(s_rec.mx);
        s_rec.size = WAV_HEADER + bytes;
        s_rec.failed = !saved;
    }
    set_idle();
    if (saved) {
        std::string ev = "{\"op\":\"write\",\"path\":";
        web_json_str(ev, path.c_str());
        web_events_publish("files.changed", (ev + "}").c_str());
    }
    web_events_publish("recorder", rec_json().c_str());
}

static std::string default_path(void)
{
    struct tm t;
    hw_get_date_time(t);
    char b[80];
    snprintf(b, sizeof(b), "/sd/data/recordings/rec-%04d%02d%02d-%02d%02d%02d.wav",
             t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec);
    return b;
}

/* ---------------------------------------------------------------- routes */

/* The path and the length asked for. false: answered 400. */
static bool read_start(web_req_t *r, std::string &path, double &max_s)
{
    std::string body;
    if (!tools_read_json(r, body)) return false;
    if (web_json_has(body, "max_s") && (!web_json_get_num(body, "max_s", &max_s) || max_s < 1 || max_s > MAX_S)) {
        web_resp_error(r, 400, "bad_request", "max_s: 1-600");
        return false;
    }
    if (!web_json_has(body, "path")) path = default_path();
    else if (!web_json_get_str(body, "path", path) || path.size() < 5 || strcasecmp(path.c_str() + path.size() - 4, ".wav")) {
        web_resp_error(r, 400, "bad_request", "path must end in .wav");
        return false;
    }
    return true;
}

/* Opens the microphone for the desktop. false: answered. */
static bool take_microphone(web_req_t *r)
{
    tools_part_refusal_t refusal = {};
    bool is_open = false;
    if (!tools_on_ui(r, [&] { is_open = open_microphone(&refusal); })) return false;
    if (tools_part_busy(r, refusal)) return false;
    if (!is_open) web_resp_error(r, 500, "internal", "the microphone did not open");
    return is_open;
}

/* The microphone was called back before anything was recorded. The app that wanted it may be closed again. */
static void answer_called_back(web_req_t *r)
{
    tools_part_refusal_t refusal = {};
    if (!tools_on_ui(r, [&] { tools_part_is_free(microphone_part, &refusal); })) return;
    if (tools_part_busy(r, refusal) || tools_busy(r, PLAYERS)) return;
    web_resp_error(r, 503, "busy", "the watch needed the microphone; try again");
}

static void start_route(web_req_t *r)
{
    std::string path, host;
    double max_s = DEFAULT_S;
    if (!read_start(r, path, max_s) || tools_busy(r, PLAYERS) || !tools_resolve(r, path, host)) return;
    if (!reserve()) {
        web_resp_error(r, 409, "conflict", "already recording");
        return;
    }
    if (!take_microphone(r)) {
        set_idle();
        return;
    }
    FILE *file = create_file(host);             /* a slow card keeps no app waiting: nothing reads yet */
    if (s_microphone.is_closed()) {
        if (file) finish_file(file, host, 0, false);
        set_idle();
        answer_called_back(r);
        return;
    }
    set_recording(path, host, (uint32_t)max_s);
    web_spawn(recorder_task, file);
    web_plat_log("[web] recording to %s", path.c_str());
    web_events_publish("recorder", rec_json().c_str());
    std::string extra = "\"path\":";
    web_json_str(extra, path.c_str());
    web_resp_ok(r, extra.c_str());
}

static void stop_route(web_req_t *r)
{
    std::unique_lock<std::mutex> lk(s_rec.mx);
    if (s_rec.state != recorder_state_t::recording) {
        web_resp_error(r, 409, "conflict", "not recording");
        return;
    }
    s_microphone.call_back();
    if (!steady_wait(s_rec.cv, lk, std::chrono::seconds(4), [] { return s_rec.state == recorder_state_t::idle; })) {
        web_resp_error(r, 500, "internal", "the recording did not stop");
        return;
    }
    if (s_rec.failed) {
        web_resp_error(r, 500, "internal", "the recording could not be written");
        return;
    }
    std::string extra = "\"path\":";
    web_json_str(extra, s_rec.path.c_str());
    extra += ",\"duration_ms\":" + tools_int(s_rec.samples / SAMPLES_PER_MS) + ",\"size\":" + tools_int(s_rec.size);
    lk.unlock();
    web_resp_ok(r, extra.c_str());
}

/* The worker finishes the file and says so. */
static void recorder_second(uint32_t now)
{
    (void)now;
    if (tools_holder(PLAYERS)) s_microphone.call_back();
    give_back_microphone();
}

static bool recorder_handle(web_req_t *r)
{
    if (strcmp(r->path, "/api/recorder") && strncmp(r->path, "/api/recorder/", 14)) return false;
    if (tools_is(r, "GET", "/api/recorder")) web_resp_json(r, 200, rec_json());
    else if (tools_is(r, "POST", "/api/recorder/start")) start_route(r);
    else if (tools_is(r, "POST", "/api/recorder/stop")) stop_route(r);
    else web_resp_error(r, 404, "not_found");
    return true;
}

static const char *const RECORDER_CAPS[] = { "recorder", NULL };
const web_tool_t web_tool_recorder = { RECORDER_CAPS, recorder_handle, NULL, recorder_second, microphone_let_go };

#endif /* FACTORY_WEB */
