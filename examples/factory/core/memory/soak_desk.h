/**
 * @file  soak_desk.h
 * @brief Where another thread, one that answers web requests, starts, stops and looks at the soak run.
 *
 * The run belongs to the UI thread, so a request is a job there: one job, which also reads the status for the
 * answer. With a second job for the status, an app that is opening by then could hold that one up until it is
 * given up, and a run that has started would be reported as "busy".
 */
#pragma once

#include "soak_run.h"

#include <functional>
#include <string>
#include <vector>

/* What the desk needs of the watch. UI thread. */
class SoakWatch {
public:
    virtual std::vector<std::string> app_names() = 0;
    /* Calls SoakRun::poll() from now on, until the run has ended. */
    virtual void keep_polling() = 0;

protected:
    ~SoakWatch() = default;
};

struct SoakStatus {
    SoakState state = SoakState::kIdle;
    std::string app;                       /* SoakRun::app() */
    uint32_t rounds_done = 0;
    size_t apps_done = 0;
    uint32_t not_opened = 0;
    SoakPlan plan = {};
    std::vector<AppRamRow> results;        /* SoakRun::results() */
    std::vector<std::string> known;        /* the names a plan may have */
};

enum class SoakReply {
    kDone,
    kUiBusy,           /* the UI thread did not get to it: nothing was started, stopped or read */
    kRunning,          /* a run is going on; its status was read */
    kUnknownApp,       /* nothing was started; the status was read */
};

class SoakDesk {
public:
    /* Runs a job on the UI thread and waits for it. false: it has not run and never will. */
    using OnUi = std::function<bool(std::function<void()>)>;

    SoakDesk(SoakRun &run, SoakWatch &watch, OnUi on_ui) : run_(run), watch_(watch), on_ui_(std::move(on_ui)) {}

    SoakReply start(const SoakPlan &plan, SoakStatus &status);
    SoakReply stop(SoakStatus &status);
    SoakReply look(SoakStatus &status);

private:
    SoakReply start_here(const SoakPlan &plan);
    SoakStatus status_here();

    SoakRun &run_;
    SoakWatch &watch_;
    OnUi on_ui_;
};
