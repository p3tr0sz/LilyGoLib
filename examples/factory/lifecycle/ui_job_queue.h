/**
 * @file  ui_job_queue.h
 * @brief Jobs other threads hand to the UI (LVGL) thread, where resources, LVGL and most of the
 *        watch's state live. Two ways to wait, for two kinds of job:
 *
 *   ui_job_run   for jobs that use nothing of the caller's frame (no [&]): waits up to the timeout,
 *                and if the UI thread was busy the job still runs later — a reboot, a stop.
 *   ui_job_call  for jobs that read or write the caller's locals ([&]): waits up to the timeout,
 *                and a job that has not started by then is taken back and never runs, so it can't
 *                touch a frame that has returned. One the UI thread has started is waited for.
 *
 * The UI thread runs the queue with ui_job_drain() (web_core.cpp's timer, every 10 ms). Neither
 * wait may be used on the UI thread itself: its job could only run after the wait gives up.
 *
 * When the UI thread has to wait for another thread itself, it holds a UiJobWaitersLetGo for that
 * time: the other thread may be waiting for a job, and the two would wait for each other.
 */
#pragma once

#include <stdint.h>

#include <functional>

/* true: the job ran. false: it had not run by the timeout; it still will. */
bool ui_job_run(std::function<void()> fn, uint32_t timeout_ms);

/* true: the job ran. false: it had not started by the timeout, and it never will. */
bool ui_job_call(std::function<void()> fn, uint32_t timeout_ms);

/* The UI thread: runs every queued job, oldest first. */
void ui_job_drain(void);

/* While one exists, both waits above end at once, as if their time were up. Only the caller of a job
 * the UI thread is in the middle of goes on waiting. UI thread. */
class UiJobWaitersLetGo {
public:
    UiJobWaitersLetGo();
    ~UiJobWaitersLetGo();
    UiJobWaitersLetGo(const UiJobWaitersLetGo &) = delete;
    UiJobWaitersLetGo &operator=(const UiJobWaitersLetGo &) = delete;
};
