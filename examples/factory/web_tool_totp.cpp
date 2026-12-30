/**
 * @file      web_tool_totp.cpp
 * @brief     TOTP authenticator (RFC 6238 / RFC 4226) shared by the web TOTP app and the native
 *            on-device TOTP app. Secrets live on the watch (/sd/totp/accounts.tsv) and the codes
 *            are computed on the watch from its own clock — the browser only displays them, so a
 *            shared secret never has to leave the device to be useful.
 *
 * The codes are computed in services/one_time_codes/.
 *
 * Routes (docs/web-api.md, TOTP; cap "totp"):
 *   GET  /api/totp[?at=<epoch>]     list accounts with their current code + seconds remaining
 *   POST /api/totp/add              {issuer?, account?, secret, digits?, period?} -> {ok, id}
 *   POST /api/totp/delete           {id, issuer?, account?} -> {ok}
 *   POST /api/totp/preview          {secret, at?, digits?, period?} -> {code, remaining_s}  (no storage)
 *
 * otpauth:// URIs are parsed in the browser into these fields, so the firmware stays field-only.
 */
#include "web_tools.h"

#if FACTORY_WEB

#include "web_internal.h"
#include "services/one_time_codes/one_time_codes.h"
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <functional>
#include <string>
#include <vector>

#define TOTP_DIR        "/sd/totp"
#define TOTP_FILE       "/sd/totp/accounts.tsv"
#define TOTP_MAX        50              /* most accounts stored */
#define TOTP_FILE_MAX   (64 * 1024)     /* more than TOTP_MAX of the longest accounts */
#define TOTP_FIELD_MAX  64              /* longest issuer / account */

/* ---------------------------------------------------------------- storage (TSV) */

struct totp_acct { std::string issuer, account, secret; int digits, period; };

static bool field_ok(const std::string &s)
{
    if (s.size() > TOTP_FIELD_MAX) return false;
    for (char c : s) if (c == '\t' || c == '\n' || c == '\r' || (unsigned char)c < 0x20) return false;
    return true;
}

enum class Loaded {
    All,            /* also when there are none yet */
    Some,           /* the file has more in it than these accounts: somebody else wrote it, or it is damaged */
    NoCard,
    Failed,
};

static Loaded load_accounts(std::vector<totp_acct> &out)
{
    out.clear();
    std::string host, all;
    const LockedFiles::Held same_card(web_files);
    if (web_fs_resolve(TOTP_FILE, host)) return Loaded::NoCard;
    if (!web_files.read_whole(host, all, TOTP_FILE_MAX)) {
        return web_files.is_missing(host) ? Loaded::All : Loaded::Failed;
    }
    Loaded loaded = Loaded::All;
    size_t pos = 0;
    while (pos < all.size()) {
        size_t nl = all.find('\n', pos);
        std::string line = all.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos);
        pos = nl == std::string::npos ? all.size() : nl + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        std::string f_[5];
        int fi = 0;
        size_t fp = 0, tab = 0;
        for (; fi < 5; fi++) {
            tab = line.find('\t', fp);
            f_[fi] = line.substr(fp, tab == std::string::npos ? std::string::npos : tab - fp);
            if (tab == std::string::npos) { fi++; break; }
            fp = tab + 1;
        }
        if (fi < 5 || out.size() == TOTP_MAX) { loaded = Loaded::Some; continue; }
        if (tab != std::string::npos) loaded = Loaded::Some;        /* a sixth field */
        totp_acct a;
        a.issuer = f_[0]; a.account = f_[1]; a.secret = f_[2];
        a.digits = atoi(f_[3].c_str()); a.period = atoi(f_[4].c_str());
        if (a.digits < 6 || a.digits > 8) a.digits = 6;
        if (a.period < 1) a.period = 30;
        out.push_back(a);
    }
    return loaded;
}

static bool save_accounts(const std::vector<totp_acct> &list)
{
    std::string dirhost;
    if (web_fs_resolve(TOTP_DIR, dirhost)) return false;
    web_files.make_folder(dirhost);
    std::string host;
    if (web_fs_resolve(TOTP_FILE, host)) return false;
    std::string all;
    for (const totp_acct &a : list) {
        all += a.issuer + "\t" + a.account + "\t" + a.secret + "\t" +
               tools_int(a.digits) + "\t" + tools_int(a.period) + "\n";
    }
    return web_files.write(host, all);
}

struct Refusal { int status; const char *code, *message; };     /* status 0: none */

/* What was not loaded would be lost with the save, so then nothing is saved. The lock is held from the load to the save, as
 * the card could be changed between them, or the accounts by the app on the watch. A file from here has 17 KB at most. */
static Refusal change_accounts(const std::function<Refusal(std::vector<totp_acct> &)> &change)
{
    const LockedFiles::Held held(web_files);
    std::vector<totp_acct> list;
    const Loaded loaded = load_accounts(list);
    if (loaded == Loaded::NoCard) return { 503, "sd_missing", "SD card not mounted" };
    if (loaded == Loaded::Failed) return { 500, "read_failed", "could not read the accounts, so none was changed" };
    if (loaded == Loaded::Some) {
        return { 409, "conflict", "accounts.tsv on the card has a line that is no account, or more than 50 accounts. Nothing was changed." };
    }
    const Refusal refusal = change(list);
    if (refusal.status) return refusal;
    if (!save_accounts(list)) return { 500, "write_failed", "could not save the accounts" };
    return {};
}

/* An id is only the place in the list, and the list can have changed since it was shown. */
static Refusal delete_account(int id, const std::function<bool(const totp_acct &)> &is_the_one)
{
    return change_accounts([&](std::vector<totp_acct> &list) -> Refusal {
        if (id < 0 || id >= (int)list.size()) return { 404, "not_found", "no such account" };
        if (!is_the_one(list[id])) return { 409, "conflict", "The accounts have changed. Nothing was removed; look at the list again." };
        list.erase(list.begin() + id);
        return {};
    });
}

/* ---------------------------------------------------------------- routes */

static void append_account_json(std::string &j, int id, const totp_acct &a, long long epoch)
{
    char code[9] = {0};
    bool ok = totp_code(a.secret, epoch, a.digits, a.period, code);
    long long rem = a.period - (epoch % a.period);
    j += "{\"id\":" + tools_int(id) + ",\"issuer\":";
    web_json_str(j, a.issuer.c_str());
    j += ",\"account\":";
    web_json_str(j, a.account.c_str());
    j += ",\"digits\":" + tools_int(a.digits) + ",\"period\":" + tools_int(a.period) + ",\"code\":";
    if (ok) web_json_str(j, code); else j += "null";
    j += ",\"remaining_s\":" + tools_int(rem) + "}";
}

static long long totp_at(web_req_t *r, long long fallback)
{
    char buf[24] = {0};
    if (web_query_get(r, "at", buf, sizeof(buf)) && buf[0]) {
        long long v = atoll(buf);
        if (v > 0) return v;
    }
    return fallback;
}

static bool totp_handle(web_req_t *r)
{
    if (tools_is(r, "GET", "/api/totp")) {
        long long epoch = totp_at(r, tools_epoch());
        std::vector<totp_acct> list;
        if (load_accounts(list) == Loaded::Failed) { web_resp_error(r, 500, "read_failed", "could not read the accounts"); return true; }
        std::string j = "{\"epoch\":" + tools_int(epoch) + ",\"accounts\":[";
        for (size_t i = 0; i < list.size(); i++) {
            if (i) j += ',';
            append_account_json(j, (int)i, list[i], epoch);
        }
        j += "]}";
        web_resp_json(r, 200, j);
        return true;
    }

    if (tools_is(r, "POST", "/api/totp/add")) {
        std::string body;
        if (!tools_read_json(r, body, 2048)) return true;
        totp_acct a;
        web_json_get_str(body, "issuer", a.issuer);
        web_json_get_str(body, "account", a.account);
        std::string secret;
        web_json_get_str(body, "secret", secret);
        double d = 6, p = 30;
        web_json_get_num(body, "digits", &d);
        web_json_get_num(body, "period", &p);
        a.digits = (int)d; a.period = (int)p;
        if (a.digits < 6 || a.digits > 8) { web_resp_error(r, 400, "bad_request", "digits must be 6-8"); return true; }
        if (a.period < 10 || a.period > 120) { web_resp_error(r, 400, "bad_request", "period must be 10-120"); return true; }
        if (a.issuer.empty() && a.account.empty()) { web_resp_error(r, 400, "bad_request", "issuer or account required"); return true; }
        if (!field_ok(a.issuer) || !field_ok(a.account)) { web_resp_error(r, 400, "bad_request", "issuer/account too long or has control chars"); return true; }
        /* Normalise + validate the secret: Base32 must decode, and we store the stripped upper form. */
        std::string decoded, norm;
        for (char c : secret) { if (strchr(" -=\t\r\n", c)) continue; norm += (c >= 'a' && c <= 'z') ? (char)(c - 32) : c; }
        if (!base32_decode(norm, decoded)) { web_resp_error(r, 400, "bad_secret", "not a valid Base32 secret"); return true; }
        a.secret = norm;
        int id = 0;
        const Refusal refusal = change_accounts([&](std::vector<totp_acct> &list) -> Refusal {
            if (list.size() >= TOTP_MAX) return { 409, "full", "too many accounts" };
            id = (int)list.size();
            list.push_back(a);
            return {};
        });
        if (refusal.status) { web_resp_error(r, refusal.status, refusal.code, refusal.message); return true; }
        std::string j = "{\"ok\":true,\"id\":" + tools_int(id) + "}";
        web_resp_json(r, 200, j);
        return true;
    }

    if (tools_is(r, "POST", "/api/totp/delete")) {
        std::string body;
        if (!tools_read_json(r, body)) return true;
        double idn = -1;
        if (!web_json_get_num(body, "id", &idn)) { web_resp_error(r, 400, "bad_request", "id"); return true; }
        std::string issuer, account;            /* older pages send neither */
        const bool has_issuer = web_json_get_str(body, "issuer", issuer), has_account = web_json_get_str(body, "account", account);
        const Refusal refusal = delete_account((int)idn, [&](const totp_acct &a) {
            return (!has_issuer || a.issuer == issuer) && (!has_account || a.account == account);
        });
        if (refusal.status) { web_resp_error(r, refusal.status, refusal.code, refusal.message); return true; }
        web_resp_ok(r);
        return true;
    }

    if (tools_is(r, "POST", "/api/totp/preview")) {
        std::string body;
        if (!tools_read_json(r, body, 1024)) return true;
        std::string secret;
        web_json_get_str(body, "secret", secret);
        double d = 6, p = 30, at = 0;
        web_json_get_num(body, "digits", &d);
        web_json_get_num(body, "period", &p);
        web_json_get_num(body, "at", &at);
        int digits = (int)d, period = (int)p;
        if (digits < 6 || digits > 8) { web_resp_error(r, 400, "bad_request", "digits must be 6-8"); return true; }
        if (period < 1) { web_resp_error(r, 400, "bad_request", "period"); return true; }
        long long epoch = at > 0 ? (long long)at : tools_epoch();
        std::string norm;
        for (char c : secret) { if (c == ' ' || c == '-' || c == '=') continue; norm += (c >= 'a' && c <= 'z') ? (char)(c - 32) : c; }
        char code[9] = {0};
        if (!totp_code(norm, epoch, digits, period, code)) { web_resp_error(r, 400, "bad_secret", "not a valid Base32 secret"); return true; }
        long long rem = period - (epoch % period);
        std::string j = "{\"code\":";
        web_json_str(j, code);
        j += ",\"remaining_s\":" + tools_int(rem) + "}";
        web_resp_json(r, 200, j);
        return true;
    }

    return false;
}

/* ---------------------------------------------------------------- native app helpers (ui_totp.cpp) */

static std::string label_of(const totp_acct &a)
{
    const std::string label = a.issuer + (a.issuer.empty() || a.account.empty() ? "" : " - ") + a.account;
    return label.empty() ? "(account)" : label;
}

/* List accounts with their current code and seconds remaining, for the on-device app. false: they could not be read. */
bool totp_list(std::vector<std::string> &labels, std::vector<std::string> &codes, std::vector<int> &remaining)
{
    labels.clear(); codes.clear(); remaining.clear();
    std::vector<totp_acct> list;
    const bool is_read = load_accounts(list) != Loaded::Failed;
    long long epoch = tools_epoch();
    for (totp_acct &a : list) {
        labels.push_back(label_of(a));
        char code[9] = {0};
        codes.push_back(totp_code(a.secret, epoch, a.digits, a.period, code) ? std::string(code) : std::string("------"));
        remaining.push_back((int)(a.period - (epoch % a.period)));
    }
    return is_read;
}

/* Delete the account at a list index (same ordering as totp_list / GET /api/totp), if it still has this label. */
bool totp_delete_index(int id, const std::string &label)
{
    return delete_account(id, [&label](const totp_acct &a) { return label_of(a) == label; }).status == 0;
}

static const char *const TOTP_CAPS[] = { "totp", NULL };
const web_tool_t web_tool_totp = { TOTP_CAPS, totp_handle, NULL, NULL, NULL };

#endif /* FACTORY_WEB */
