/**
 * @file  sample_work.h
 * @brief Work the sample app does beside the UI thread, so that the tests can close an app in the middle of work.
 *
 * The app holds the task and never waits for it itself: when the app is destroyed, the task is, and that stops the work
 * (services/background_task/). The work knows nothing of the app.
 */
#pragma once

#include "services/background_task/background_task.h"

namespace sample {

class SampleWork {
public:
    void start();                       /* goes on until the app is closed */
    void start_failing();
    const char *state() const;          /* "idle", "busy", "done", "failed", or why it did not start */

private:
    TaskStart last_start_ = TaskStart::Started;
    BackgroundTask task_{ "sample", 4096, std::chrono::milliseconds(500) };
};

}   // namespace sample
