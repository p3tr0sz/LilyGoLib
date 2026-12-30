/**
 * @file  web_files_host_test.cpp
 * @brief Host tests of the accounts, Wardrive, rules and scripts: what a bad or full card costs, what the browser is told,
 *        and that a slow browser stops nobody. The test takes the place of the server (tools/run_web_files_host_test.sh).
 */
#include "host_test.h"

#include "../core/memory/tests/temporary_folder.h"
#include "../services/wifi/background_wifi_scan.h"
#include "../web_tools.h"

#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <signal.h>
#include <sys/resource.h>
#include <thread>

bool totp_list(std::vector<std::string> &labels, std::vector<std::string> &codes, std::vector<int> &remaining);
bool totp_delete_index(int id);

namespace {

int s_held = 0;
std::string s_card;                         /* "" when none is in */
std::string s_request_body;
std::string s_query;                        /* the value of its only parameter */
int s_status = 0;
std::string s_answer;
int s_times_given_back = 0;                 /* the lock, so that another thread can have it */
bool s_ui_had_to_wait = false;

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

int ask(const web_tool_t &tool, const char *method, const char *path, const std::string &body = "{}")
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

struct Card {
    Card() : accounts(folder.file("card/totp/accounts.tsv")), accounts_folder(folder.file("card/totp")),
             csv(folder.file("card/a.csv")), rule(folder.file("card/automation/a.json")), rules(folder.file("card/automation")),
             script(folder.file("card/scripts/a.scr")), scripts(folder.file("card/scripts")), root(folder.file("card"))
    {
        mkdir(root.c_str(), 0775);
        s_card = root;
    }
    ~Card() { s_card.clear(); s_query.clear(); }

    TemporaryFolder folder;
    const std::string accounts, accounts_folder, csv, rule, rules, script, scripts, root;
};

struct FullCard {
    FullCard() : handler(signal(SIGXFSZ, SIG_IGN))
    {
        getrlimit(RLIMIT_FSIZE, &before);
        struct rlimit limit = before;
        limit.rlim_cur = 40;
        setrlimit(RLIMIT_FSIZE, &limit);
    }
    ~FullCard()
    {
        setrlimit(RLIMIT_FSIZE, &before);
        signal(SIGXFSZ, handler);
    }

    void (*handler)(int);
    struct rlimit before;
};

const char *const AN_ACCOUNT = "{\"issuer\":\"Mail\",\"account\":\"me\",\"secret\":\"JBSWY3DPEHPK3PXP\"}";
const char *const EXPORT = "{\"path\":\"/sd/a.csv\"}";

}   // namespace

/* ---------------------------------------------------------------- the server, as far as these tools use it */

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

/* ---------------------------------------------------------------- the accounts */

TEST(accounts_begin_with_none_and_are_kept)
{
    const Card card;
    EXPECT_EQ(ask(web_tool_totp, "GET", "/api/totp"), 200);
    EXPECT_TRUE(answer_has("\"accounts\":[]"));
    EXPECT_EQ(s_times_given_back, 1);           /* "none yet" is about the card that was read */
    for (int i = 0; i < 3; i++) EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/add", AN_ACCOUNT), 200);
    EXPECT_TRUE(answer_has("\"id\":2"));
    EXPECT_EQ(s_times_given_back, 1);           /* no other card and no other change between the load and the save */
    EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/delete", "{\"id\":1}"), 200);
    EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/delete", "{\"id\":2}"), 404);
    EXPECT_TRUE(contents_of(card.accounts) == "Mail\tme\tJBSWY3DPEHPK3PXP\t6\t30\nMail\tme\tJBSWY3DPEHPK3PXP\t6\t30\n");
}

TEST(accounts_that_cannot_be_read_are_not_replaced)
{
    const Card card;
    std::vector<std::string> labels, codes;
    std::vector<int> remaining;
    EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/add", AN_ACCOUNT), 200);
    const std::string before = contents_of(card.accounts);
    chmod(card.accounts.c_str(), 0);
    EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/add", AN_ACCOUNT), 500);
    EXPECT_TRUE(answer_has("read_failed"));
    EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/delete", "{\"id\":0}"), 500);
    EXPECT_TRUE(answer_has("read_failed"));
    EXPECT_EQ(ask(web_tool_totp, "GET", "/api/totp"), 500);
    EXPECT_FALSE(totp_delete_index(0));
    EXPECT_FALSE(totp_list(labels, codes, remaining));
    chmod(card.accounts.c_str(), 0600);
    EXPECT_TRUE(contents_of(card.accounts) == before);
    EXPECT_TRUE(totp_list(labels, codes, remaining));
    EXPECT_EQ(labels.size(), 1u);
}

TEST(accounts_tell_a_full_card_from_none)
{
    {
        const Card card;
        EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/add", AN_ACCOUNT), 200);
        const std::string before = contents_of(card.accounts);
        {
            const FullCard full;
            EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/add", AN_ACCOUNT), 500);
            EXPECT_TRUE(answer_has("write_failed"));
        }
        EXPECT_TRUE(contents_of(card.accounts) == before);
    }
    EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/add", AN_ACCOUNT), 503);
    EXPECT_TRUE(answer_has("sd_missing"));
    EXPECT_EQ(ask(web_tool_totp, "POST", "/api/totp/delete", "{\"id\":0}"), 503);
    EXPECT_EQ(ask(web_tool_totp, "GET", "/api/totp"), 200);
}

/* ---------------------------------------------------------------- Wardrive */

TEST(wardrive_sends_nothing_with_its_mutex_held)
{
    const Card card;
    s_ui_had_to_wait = false;
    EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/scan"), 409);
    EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/start"), 200);
    EXPECT_TRUE(answer_has("\"running\":true"));
    EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/scan"), 202);
    EXPECT_EQ(ask(web_tool_wardrive, "GET", "/api/wardrive"), 200);
    EXPECT_TRUE(answer_has("\"ssid\":\"Home\"") && answer_has("\"scanning\":false"));
    EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/export", EXPORT), 200);
    EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/stop"), 200);
    EXPECT_TRUE(answer_has("\"running\":false") && answer_has("\"count\":1"));
    EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/clear"), 200);
    EXPECT_TRUE(answer_has("\"count\":0"));
    EXPECT_FALSE(s_ui_had_to_wait);
}

TEST(wardrive_tells_a_full_card_from_none_and_keeps_the_last_export)
{
    {
        const Card card;
        EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/start"), 200);
        EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/scan"), 202);
        EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/export", EXPORT), 200);
        EXPECT_TRUE(answer_has("\"rows\":1,\"skipped\":0"));
        const std::string before = contents_of(card.csv);
        EXPECT_TRUE(before.find("00:11:22:33:44:55,Home") != std::string::npos);
        {
            const FullCard full;
            EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/export", EXPORT), 500);
            EXPECT_TRUE(answer_has("write_failed"));
        }
        EXPECT_TRUE(contents_of(card.csv) == before);
        EXPECT_TRUE(contents_of(card.csv + ".tmp").empty());
    }
    EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/export", EXPORT), 503);
    EXPECT_TRUE(answer_has("sd_missing"));
    EXPECT_EQ(ask(web_tool_wardrive, "POST", "/api/wardrive/export", "{\"path\":\"/etc/a.csv\"}"), 400);
    wardrive_stop();
}

/* ---------------------------------------------------------------- rules and scripts */

TEST(a_rule_that_cannot_be_read_is_not_replaced)
{
    const Card card;
    const std::string rule = "{\"id\":\"a\",\"on\":\"nfc.tag\",\"note\":\"" + std::string(9000, 'x') + "\"}";
    EXPECT_EQ(ask(web_tool_automation, "POST", "/api/automation/save", "{\"id\":\"a\",\"on\":\"nfc.tag\"}"), 200);
    EXPECT_TRUE(automation_set_enabled("a", false));
    const std::string before = contents_of(card.rule);
    EXPECT_TRUE(before == "{\"id\":\"a\",\"on\":\"nfc.tag\",\"enabled\":false}");
    s_query = "a";
    chmod(card.rule.c_str(), 0);
    EXPECT_FALSE(automation_set_enabled("a", true));
    EXPECT_EQ(ask(web_tool_automation, "GET", "/api/automation/read"), 500);
    EXPECT_EQ(ask(web_tool_automation, "GET", "/api/automation/list"), 200);
    EXPECT_TRUE(answer_has("\"rules\":[]"));
    chmod(card.rule.c_str(), 0600);
    EXPECT_TRUE(contents_of(card.rule) == before);
    EXPECT_EQ(ask(web_tool_automation, "GET", "/api/automation/read"), 200);

    FILE *const file = fopen(card.rule.c_str(), "wb");      /* longer than a rule may be, by another program */
    fputs(rule.c_str(), file);
    fclose(file);
    EXPECT_FALSE(automation_set_enabled("a", false));
    EXPECT_TRUE(contents_of(card.rule) == rule);
    EXPECT_TRUE(automation_delete_rule("a"));
    EXPECT_EQ(ask(web_tool_automation, "GET", "/api/automation/read"), 404);
}

TEST(a_part_of_a_script_is_not_given_to_the_editor)
{
    const Card card;
    s_query = "a.scr";
    EXPECT_EQ(ask(web_tool_script, "GET", "/api/script/read"), 404);
    EXPECT_EQ(ask(web_tool_script, "POST", "/api/script/save", "{\"name\":\"a.scr\",\"source\":\"echo 1\"}"), 200);
    EXPECT_EQ(ask(web_tool_script, "GET", "/api/script/read"), 200);
    EXPECT_TRUE(answer_has("echo 1"));
    EXPECT_EQ(ask(web_tool_script, "GET", "/api/script/list"), 200);
    EXPECT_TRUE(answer_has("\"scripts\":[{\"name\":\"a.scr\",\"size\":6}]"));
    {
        const FullCard full;
        const std::string longer = "{\"name\":\"a.scr\",\"source\":\"" + std::string(100, 'x') + "\"}";
        EXPECT_EQ(ask(web_tool_script, "POST", "/api/script/save", longer), 500);
    }
    EXPECT_TRUE(contents_of(card.script) == "echo 1");
    chmod(card.script.c_str(), 0);
    EXPECT_EQ(ask(web_tool_script, "GET", "/api/script/read"), 500);
    chmod(card.script.c_str(), 0600);
    FILE *const file = fopen(card.script.c_str(), "wb");
    fputs(std::string(17000, 'x').c_str(), file);
    fclose(file);
    EXPECT_EQ(ask(web_tool_script, "GET", "/api/script/read"), 500);
    EXPECT_EQ(ask(web_tool_script, "POST", "/api/script/delete", "{\"name\":\"a.scr\"}"), 200);
}
