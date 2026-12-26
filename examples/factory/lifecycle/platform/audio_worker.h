/**
 * @file  audio_worker.h
 * @brief The audio player's task, there only while audio is wanted: its first request starts it,
 *        and after 10 s with nothing to play it exits and gives its 16 KB of internal RAM back
 *        (task stacks can't live in PSRAM on this core). worker_state.h decides, race-free.
 *
 * Audio comes from apps, the web desktop, beeps and the boot sound, so this is not an app lease:
 * the request queue (hal_interface.cpp, made at boot) stays, and only the task comes and goes.
 * The watch only: the simulator has no player.
 *
 *   static void playerTask(void *)                  // hal_interface.cpp
 *   {
 *       audio_params_t params;
 *       while (audio_worker_wait()) {
 *           forget_old_stop_requests();             // a stop from here on is meant for this request
 *           if (!audio_worker_take(&params)) continue;
 *           play(params);
 *           audio_worker_finished();
 *       }
 *       audio_worker_exit();
 *   }
 */
#pragma once

#ifdef ARDUINO

#include "hal_interface.h"         /* audio_params_t */

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

/* At boot, once: the queue of audio_params_t requests and the task that plays them. */
void audio_worker_init(QueueHandle_t requests, TaskFunction_t player_task);

/* Any task, not an interrupt: starts the player task if none runs, then queues the request without
 * waiting. false: not queued (the queue is full, or the task couldn't start, which is logged) —
 * nothing plays, as when the player is busy. */
bool audio_worker_send(const audio_params_t *request);

/* The player task: waits up to 10 s for a request, which stays in the queue. false: none came, or audio is
 * paused; the task's next and last call is audio_worker_exit(). */
bool audio_worker_wait(void);

/* The player task: takes the request. false: somebody has emptied the queue since. */
bool audio_worker_take(audio_params_t *request);

/* The player task, when the request it took has been played, or could not be. */
void audio_worker_finished(void);

/* The player task's last call: logs and deletes the task. */
void audio_worker_exit(void);

/* Deletes the player task wherever it is and drops queued requests (hw_sleep, before deep sleep);
 * the caller resets the player's event bits. The next request starts a new task. */
void audio_worker_stop(void);

/* Refuses every sound until audio_worker_resume() and tells the player task to leave once it has nothing to play. The
 * caller stops what plays now and waits until audio_worker_running() says false. */
void audio_worker_pause(void);
void audio_worker_resume(void);

/* A player task exists: playing, or waiting for its next request. */
bool audio_worker_running(void);

/* It has taken a request and is not done with it, also while it still opens the file. */
bool audio_worker_is_working(void);

/* After a stop: waits until it is done with its request. false: it still works after `limit_ms`. UI thread, with the
 * board lock held: the lock is given back meanwhile, as the player closes the sound chip with it. */
bool audio_worker_wait_until_done(uint32_t limit_ms);

#endif /* ARDUINO */
