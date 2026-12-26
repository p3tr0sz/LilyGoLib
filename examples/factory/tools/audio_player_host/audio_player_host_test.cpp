#if defined(AUDIO_PLAYER_HOST_TEST)
/**
 * @file  audio_player_host_test.cpp
 * @brief The end of a sound while the UI thread waits for it and holds the board lock: the real audio_worker_esp.cpp,
 *        audio_pause_esp.cpp, board lock and speaker, over threads. The player's loop and the two calls that stop it
 *        follow playerTask(), hw_set_play_stop() and web_hw_audio_stop(). run_audio_player_host_test.sh builds it.
 */
#include "tools/host_test.h"

#include "core/memory/memory_probe.h"
#include "core/lifecycle/app_lease.h"
#include "core/lifecycle/lifecycle_log.h"
#include "core/lifecycle/part_hold.h"
#include "services/audio/audio_pause.h"
#include "services/audio/esp/audio_worker.h"
#include "services/service_pauses/service_pauses.h"
#include "core/lifecycle/watch_parts.h"
#include "services/board/board_lock.h"

#include <atomic>
#include <chrono>
#include <thread>

internal_ram_t internal_ram_now(void) { return { 40 * 1024, 20 * 1024 }; }
void lifecycle_log(const char *) {}

namespace {

constexpr uint32_t STOP_LIMIT_MS = 300;             /* AUDIO_STOP_WAIT_TIMEOUT_MS */
constexpr uint32_t STACK_FREED_MS = 20;

std::atomic<bool> s_has_to_end{false};              /* PLAYER_END */
std::atomic<bool> s_plays{false};
std::atomic<bool> s_is_stuck{false};                /* as in the connect of a station that does not answer */

void wait_a_moment(void) { std::this_thread::sleep_for(std::chrono::milliseconds(1)); }

void play_until_told_to_end(void)
{
    s_plays = true;
    while (!s_has_to_end || s_is_stuck) wait_a_moment();
    board_lock_take();                              /* AudioOutputLilyGo::closeOutput() closes the sound chip with it */
    board_lock_give();
    s_plays = false;
}

void player_task(void *)
{
    audio_params_t sound;
    while (audio_worker_wait()) {
        s_has_to_end = false;
        if (!audio_worker_take(&sound)) continue;
        if (sound.event == APP_EVENT_PLAY) play_until_told_to_end();
        audio_worker_finished();
    }
    audio_worker_exit();
}

void let_the_desktop_go(void);
PartHold s_desktop(speaker_part, "the web desktop", let_the_desktop_go);

void let_the_desktop_go(void)
{
    hw_set_play_stop();
    if (!audio_worker_is_working()) s_desktop.give_back();
}

/* The UI thread in an event of LVGL: it holds the board lock, more than once. */
struct UiThread {
    UiThread()
    {
        static const QueueHandle_t requests = [] {
            board_lock_create();
            const QueueHandle_t queue = xQueueCreate(1, sizeof(audio_params_t));
            audio_worker_init(queue, player_task);
            return queue;
        }();
        (void)requests;
        board_lock_take();
        board_lock_take();
    }

    ~UiThread()
    {
        s_is_stuck = false;
        while (!audio_pause()) {}
        audio_resume();
        s_desktop.give_back();
        board_lock_give();
        board_lock_give();
        fake_tasks_join();
    }

    void play()
    {
        const audio_params_t music = { APP_EVENT_PLAY };
        EXPECT_TRUE(audio_worker_send(&music));
        while (!s_plays) wait_a_moment();
    }
};

struct OpenApp {
    OpenApp() : is_open(app_lease_acquire(&lease, speaker_app_resources, &error)) {}
    ~OpenApp() { app_lease_release(&lease); }
    app_lease_t lease = APP_LEASE_EMPTY;
    resource_error_t error = {};
    const bool is_open;
};

}  // namespace

void hw_set_play_stop()
{
    s_has_to_end = true;
    audio_worker_wait_until_done(STOP_LIMIT_MS);
}

TEST(sound_has_ended_after_a_stop_although_the_player_closes_the_chip_with_the_board_lock)
{
    UiThread ui;
    ui.play();
    hw_set_play_stop();
    EXPECT_FALSE(audio_worker_is_working());
    EXPECT_FALSE(s_plays);
}

TEST(app_gets_the_speaker_at_the_first_try_while_the_desktop_plays_music)
{
    UiThread ui;
    resource_error_t error = {};
    EXPECT_TRUE(s_desktop.take(&error));
    ui.play();
    const OpenApp player;
    EXPECT_TRUE(player.is_open);
    EXPECT_STREQ(player.error.message, "");
    EXPECT_FALSE(s_desktop.is_held());
}

TEST(app_is_refused_while_the_music_cannot_end_and_gets_the_speaker_after_it)
{
    UiThread ui;
    resource_error_t error = {};
    EXPECT_TRUE(s_desktop.take(&error));
    ui.play();
    s_is_stuck = true;
    const uint32_t before = millis();
    {
        const OpenApp refused;
        EXPECT_FALSE(refused.is_open);
        EXPECT_STREQ(refused.error.message, "Speaker is in use by the web desktop.");
    }
    EXPECT_TRUE(millis() - before >= STOP_LIMIT_MS && millis() - before < STOP_LIMIT_MS + 10);
    s_is_stuck = false;
    const OpenApp player;
    EXPECT_TRUE(player.is_open);
}

TEST(pause_of_all_sound_does_not_wait_for_the_limit_of_a_stop)
{
    UiThread ui;
    ui.play();
    const uint32_t before = millis();
    EXPECT_TRUE(audio_pause());
    EXPECT_TRUE(millis() - before < STOP_LIMIT_MS);
    EXPECT_FALSE(audio_worker_running());
    const audio_params_t beep = { APP_EVENT_PLAY };
    EXPECT_FALSE(audio_worker_send(&beep));
    audio_resume();
}

/* No task may play any more, but the last one can still be on its way out, on the stack the app wants. */
TEST(pause_of_all_sound_gives_a_player_that_has_already_decided_to_leave_the_time_to_free_its_stack)
{
    UiThread ui;
    const uint32_t before = millis();
    EXPECT_FALSE(audio_worker_running());
    EXPECT_TRUE(audio_pause());
    EXPECT_TRUE(millis() - before >= STACK_FREED_MS);
    audio_resume();
}

TEST(app_that_pauses_audio_ends_the_music_of_the_desktop_and_has_the_speaker)
{
    UiThread ui;
    resource_error_t error = {};
    EXPECT_TRUE(s_desktop.take(&error));
    ui.play();
    EXPECT_TRUE(audio_paused.acquire(&audio_paused, &error));
    EXPECT_FALSE(audio_worker_running());
    EXPECT_FALSE(s_desktop.take(&error));
    audio_paused.release(&audio_paused);
    EXPECT_TRUE(s_desktop.take(&error));
    ui.play();
}

/* The speaker is asked for before the player's task: only its owner knows whose music it is. */
TEST(app_that_pauses_audio_is_told_whose_music_does_not_end)
{
    UiThread ui;
    resource_error_t error = {};
    EXPECT_TRUE(s_desktop.take(&error));
    ui.play();
    s_is_stuck = true;
    EXPECT_FALSE(audio_paused.acquire(&audio_paused, &error));
    EXPECT_STREQ(error.message, "Speaker is in use by the web desktop.");
}

TEST(stop_when_nothing_plays_waits_for_nothing)
{
    UiThread ui;
    const uint32_t before = millis();
    hw_set_play_stop();
    EXPECT_EQ(millis(), before);
}

#endif /* AUDIO_PLAYER_HOST_TEST */
