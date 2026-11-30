/**
 * @file  web_log_sd.cpp
 * @brief Persist the console log to the SD card so a crash reboot keeps the lines that explain
 *        it. The RAM ring (web_tool_system.cpp, GET /api/logs) is lost on reboot; this appends
 *        the same lines to <sd>/log/session.log. On the first write each boot the previous
 *        session's file is rotated aside (previous.log) for post-crash reading, and the current
 *        file is rotated again when it passes a size cap so the log stays bounded.
 *
 *        The SD root is found the same way as hw_config.cpp: "/sd" on the watch when a card is
 *        inserted, the sim_sd folder in the simulator. Writes are small appends on the monitor
 *        tool's once-a-second callback (the UI thread, as hw_config's SD mirror already is), so
 *        no extra task — and no extra internal-RAM stack — is spent on logging.
 */
#include "web_log_sd.h"

#if FACTORY_WEB

#include "hal_interface.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define LOG_DIR         "log"
#define LOG_CURRENT     "session.log"
#define LOG_PREVIOUS    "previous.log"
#define LOG_MAX_BYTES   (256 * 1024)        /* roll the file aside past this; bounds it to ~2x */

static const char *sd_root(void)
{
#ifdef ARDUINO
    return hw_is_sd_insert() ? "/sd" : NULL;
#else
    const char *env = getenv("TWATCH_SIM_SD");
    const char *root = env && *env ? env : "sim_sd";
    struct stat st;
    return stat(root, &st) == 0 && S_ISDIR(st.st_mode) ? root : NULL;
#endif
}

/* Move current -> previous. FAT can't rename over an existing file (as hw_config.cpp notes), so
 * drop the old previous.log first. A no-op when there is no current file yet. */
static void rotate(const std::string &current, const std::string &previous)
{
    struct stat st;
    if (stat(current.c_str(), &st) != 0) return;
    remove(previous.c_str());
    rename(current.c_str(), previous.c_str());
}

bool web_log_sd_write(const std::string &text)
{
    if (text.empty()) return false;
    const char *root = sd_root();
    if (!root) return false;

    std::string dir = std::string(root) + "/" LOG_DIR;
    std::string current = dir + "/" LOG_CURRENT;
    std::string previous = dir + "/" LOG_PREVIOUS;
    mkdir(dir.c_str(), 0775);

    /* First write this boot: keep the last session's log (the pre-crash lines if it crashed). */
    static bool s_rotated = false;
    if (!s_rotated) {
        rotate(current, previous);
        s_rotated = true;
    }
    /* Keep the file bounded: roll it aside once it passes the cap. */
    struct stat st;
    if (stat(current.c_str(), &st) == 0 && st.st_size >= LOG_MAX_BYTES) rotate(current, previous);

    FILE *f = fopen(current.c_str(), "a");
    if (!f) return false;
    bool ok = fwrite(text.data(), 1, text.size(), f) == text.size();
    ok = fflush(f) == 0 && ok;
    ok = fclose(f) == 0 && ok;
    return ok;
}

#endif /* FACTORY_WEB */
