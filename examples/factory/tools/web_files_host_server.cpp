#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  web_files_host_server.cpp
 * @brief The server as far as the tools of web_files_host_test.cpp use it. Sending takes long here, and meanwhile the app
 *        on the watch wants to show the state of Wardrive.
 */
#include "web_files_host_server.h"

#include "host_test.h"
#include "../services/wifi/background_wifi_scan.h"

#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

std::string s_card, s_query;
int s_times_given_back = 0;
bool s_ui_had_to_wait = false;

namespace {

int s_held = 0;
std::string s_request_body;
int s_status = 0;
std::string s_answer;

/* The app on the watch shows the state of Wardrive. */
class WatchApp {
public:
    WatchApp() : thread_([this] {
        int count;
        wardrive_counts(nullptr, nullptr, &count, nullptr, nullptr);
        const std::lock_guard<std::mutex> lock(mutex_);
        has_shown_it_ = true;
        shown_.notify_all();
    }) {}
    ~WatchApp() { thread_.join(); }

    bool shows_it_within(std::chrono::seconds time)
    {
        std::unique_lock<std::mutex> lock(mutex_);
        return shown_.wait_for(lock, time, [this] { return has_shown_it_; });
    }

private:
    std::mutex mutex_;
    std::condition_variable shown_;
    bool has_shown_it_ = false;
    std::thread thread_;                    /* the last one, as it uses the others */
};
std::vector<std::unique_ptr<WatchApp>> s_watch_apps;

/* Sending takes long. */
void send(int status, const std::string &json)
{
    EXPECT_EQ(s_held, 0);
    s_status = status;
    s_answer = json;
    s_watch_apps.push_back(std::make_unique<WatchApp>());
    if (!s_watch_apps.back()->shows_it_within(std::chrono::seconds(1))) s_ui_had_to_wait = true;
}

}   // namespace

int ask(const web_tool_t &tool, const char *method, const char *path, const std::string &body)
{
    web_req_t request = {};
    snprintf(request.method, sizeof(request.method), "%s", method);
    snprintf(request.path, sizeof(request.path), "%s", path);
    s_request_body = body;
    s_status = s_times_given_back = 0;
    EXPECT_TRUE(tool.handle(&request));
    EXPECT_EQ(s_held, 0);
    s_watch_apps.clear();
    return s_status;
}

bool answer_has(const char *text)
{
    return s_answer.find(text) != std::string::npos;
}

/* ---------------------------------------------------------------- what the tools call */

const LockedFiles web_files([] { s_held++; }, [] { if (--s_held == 0) s_times_given_back++; }, [] {});

void web_resp_json(web_req_t *, int status, const std::string &json, const char *) { send(status, json); }
void web_resp_ok(web_req_t *, const char *) { send(200, "{\"ok\":true}"); }
void web_resp_error(web_req_t *, int status, const char *code, const char *, const char *) { send(status, code); }
void web_events_publish(const char *, const char *json) { send(0, json); }
void web_events_subscribe(web_event_sink_t, void *) {}
void web_notify_raise(const std::string &, const std::string &, const std::string &, bool, bool, const char *) {}
int term_exec(std::string &, const std::string &, std::string &) { return 0; }
uint32_t tools_now_ms(void) { return 0; }

bool web_query_get(const web_req_t *, const char *, char *out, size_t bytes)
{
    snprintf(out, bytes, "%s", s_query.c_str());
    return !s_query.empty();
}

int web_fs_resolve(const char *path, std::string &host, std::string *)
{
    if (strncmp(path, "/sd/", 4) != 0 && strcmp(path, "/sd") != 0) return 400;
    host = s_card + (path + 3);
    return s_card.empty() ? 503 : 0;
}

bool tools_resolve(web_req_t *r, const std::string &path, std::string &host, std::string *)
{
    const int status = web_fs_resolve(path.c_str(), host);
    if (status) web_resp_error(r, status, status == 503 ? "sd_missing" : "bad_request");
    return status == 0;
}

bool tools_is(const web_req_t *r, const char *method, const char *path)
{
    return strcmp(r->method, method) == 0 && strcmp(r->path, path) == 0;
}

bool tools_read_json(web_req_t *, std::string &body, size_t) { body = s_request_body; return true; }
bool tools_scans_paused(web_req_t *) { return false; }
long long tools_epoch(void) { return 1700000000; }
std::string tools_int(long long value) { return std::to_string(value); }
std::string tools_num(double value, int) { return std::to_string(value); }
const char *web_plat_fw_version(void) { return "test"; }
void web_plat_log(const char *, ...) {}
void web_spawn(void (*work)(void *), void *argument) { work(argument); }

bool web_hw_gnss_read(web_hw_gnss_t *out)
{
    out->fix = true;
    return true;
}

SharedWifiScan &shared_wifi_scan()
{
    struct NoRadio : WifiScanRadio {
        RadioScan look() override { return RadioScan::Unknown; }
        bool start() override { return false; }
        void stop() override {}
        void take(std::vector<WifiNetwork> &) override {}
        void forget() override {}
    };
    struct NoClock : WifiScanClock {
        std::chrono::milliseconds now() override { return {}; }
        void sleep(std::chrono::milliseconds) override {}
    };
    static NoRadio radio;
    static NoClock clock;
    static SharedWifiScan scan(radio, clock);
    return scan;
}

WifiScanEnd background_wifi_scan(SharedWifiScan &, std::vector<WifiNetwork> &found)
{
    WifiNetwork network = {};
    snprintf(network.bssid, sizeof(network.bssid), "00:11:22:33:44:55");
    snprintf(network.ssid, sizeof(network.ssid), "Home");
    found.push_back(network);
    return WifiScanEnd::Complete;
}

#endif
