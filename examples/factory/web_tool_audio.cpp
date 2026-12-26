/**
 * @file      web_tool_audio.cpp
 * @brief     Player (docs/web-api.md, "Recorder and player").
 *
 *            Hands a file to the watch's music player, and holds the speaker while it plays. An app that
 *            uses the speaker takes it back: the music stops before the app is built, and requests get
 *            503 busy until the app has closed.
 */
#include "web_tools.h"

#if FACTORY_WEB

#include "core/lifecycle/watch_parts.h"

#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <mutex>

static void player_let_go(void);
static PartHold s_speaker(speaker_part, "the web desktop", player_let_go);     /* UI thread */

static std::mutex s_play_mx;
static std::string s_play_path;
static bool s_playing = false;
static int s_volume = -1;               /* last known, read on the UI thread */

static std::string audio_json(void)
{
    std::lock_guard<std::mutex> lk(s_play_mx);
    std::string j = std::string("{\"playing\":") + (s_playing ? "true" : "false") + ",\"path\":";
    if (s_play_path.empty()) j += "null";
    else web_json_str(j, s_play_path.c_str());
    return j + ",\"volume\":" + tools_int(s_volume < 0 ? 0 : s_volume) + "}";
}

static void set_playing(bool on, const std::string *path = NULL)
{
    {
        std::lock_guard<std::mutex> lk(s_play_mx);
        s_playing = on;
        if (path) s_play_path = *path;
    }
    web_events_publish("audio", audio_json().c_str());
}

/* A file to play: what the desktop calls it, and where it is. */
struct music_file_t { std::string path, root, host; };

/* UI thread. false: an app has the speaker, or the player did not start. */
static bool play(const music_file_t &file, tools_part_refusal_t *refusal)
{
    if (!tools_part_take(s_speaker, refusal)) return false;
    const char *fs_path = file.path.c_str() + 1 + file.root.size();     /* "/sd/data/x.wav" -> "/data/x.wav" */
    if (web_hw_audio_play(file.root.c_str(), fs_path, file.host.c_str())) {
        set_playing(true, &file.path);
        return true;
    }
    if (!web_hw_audio_playing()) s_speaker.give_back();
    return false;
}

/* UI thread: an app wants the speaker, or the server stops. While the player has not stopped the speaker is
 * still in use, and the app is refused; audio_second() gives it back when the player has. */
static void player_let_go(void)
{
    if (!s_speaker.is_held()) return;
    web_hw_audio_stop();
    if (web_hw_audio_playing()) return;
    s_speaker.give_back();
    set_playing(false);
}

static bool is_a_file(const std::string &host)
{
    struct stat st;
    web_plat_io_lock();
    const bool is_file = stat(host.c_str(), &st) == 0 && S_ISREG(st.st_mode);
    web_plat_io_unlock();
    return is_file;
}

static void play_route(web_req_t *r)
{
    std::string body;
    music_file_t file;
    if (!tools_read_json(r, body)) return;
    if (!web_json_get_str(body, "path", file.path)) {
        web_resp_error(r, 400, "bad_request", "path");
        return;
    }
    if (!tools_resolve(r, file.path, file.host, &file.root)) return;
    if (!is_a_file(file.host)) {
        web_resp_error(r, 404, "not_found");
        return;
    }
    const char *dot = strrchr(file.path.c_str(), '.');
    if (!dot || (strcasecmp(dot, ".wav") && strcasecmp(dot, ".mp3"))) {
        web_resp_error(r, 400, "bad_request", "WAV or MP3 only");
        return;
    }
    tools_part_refusal_t refusal = {};
    bool is_playing = false;
    if (!tools_on_ui(r, [&] { is_playing = play(file, &refusal); })) return;
    if (tools_part_busy(r, refusal)) return;
    if (is_playing) web_resp_ok(r);
    else web_resp_error(r, 500, "internal", "the player did not start");
}

static void patch_route(web_req_t *r)
{
    std::string body;
    if (!tools_read_json(r, body)) return;
    double v;
    if (web_json_has(body, "volume")) {
        if (!web_json_get_num(body, "volume", &v) || v < 0 || v > 100) {
            web_resp_error(r, 400, "bad_request", "volume 0-100");
            return;
        }
        web_ui_call([&] { web_hw_audio_set_volume((int)v); s_volume = web_hw_audio_volume(); });
        web_events_publish("audio", audio_json().c_str());
    }
    web_resp_json(r, 200, audio_json());
}

static void audio_second(uint32_t now)
{
    (void)now;
    s_volume = web_hw_audio_volume();
    if (!s_speaker.is_held() || web_hw_audio_playing()) return;
    s_speaker.give_back();
    set_playing(false);
}

/* Also ends what the watch's own Player plays. */
static void stop_route(web_req_t *r)
{
    web_ui_run([] {
        if (s_speaker.is_held()) player_let_go();
        else web_hw_audio_stop();
    });
    set_playing(false);
    web_resp_ok(r);
}

static bool audio_handle(web_req_t *r)
{
    if (strcmp(r->path, "/api/audio") && strncmp(r->path, "/api/audio/", 11)) return false;
    if (tools_is(r, "GET", "/api/audio")) {
        web_ui_run([] { s_volume = web_hw_audio_volume(); });
        web_resp_json(r, 200, audio_json());
    } else if (tools_is(r, "PATCH", "/api/audio")) patch_route(r);
    else if (tools_is(r, "POST", "/api/audio/play")) play_route(r);
    else if (tools_is(r, "POST", "/api/audio/stop")) stop_route(r);
    else web_resp_error(r, 404, "not_found");
    return true;
}

static const char *const AUDIO_CAPS[] = { "audio.play", NULL };
const web_tool_t web_tool_audio = { AUDIO_CAPS, audio_handle, NULL, audio_second, player_let_go };

#endif /* FACTORY_WEB */
