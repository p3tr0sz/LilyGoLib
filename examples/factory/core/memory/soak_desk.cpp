/**
 * @file  soak_desk.cpp
 * @brief Starting, stopping and looking at the soak run from another thread (soak_desk.h).
 */
#include "soak_desk.h"

#include <algorithm>

SoakReply SoakDesk::start(const SoakPlan &plan, SoakStatus &status)
{
    SoakReply reply = SoakReply::kUiBusy;
    on_ui_([&] {
        reply = start_here(plan);
        status = status_here();
    });
    return reply;
}

SoakReply SoakDesk::stop(SoakStatus &status)
{
    const bool stopped = on_ui_([&] {
        run_.stop();
        status = status_here();
    });
    return stopped ? SoakReply::kDone : SoakReply::kUiBusy;
}

SoakReply SoakDesk::look(SoakStatus &status)
{
    return on_ui_([&] { status = status_here(); }) ? SoakReply::kDone : SoakReply::kUiBusy;
}

SoakReply SoakDesk::start_here(const SoakPlan &plan)
{
    const std::vector<std::string> known = watch_.app_names();
    for (const std::string &app : plan.apps) {
        if (std::find(known.begin(), known.end(), app) == known.end()) return SoakReply::kUnknownApp;
    }
    if (!run_.start(plan)) return SoakReply::kRunning;
    watch_.keep_polling();
    return SoakReply::kDone;
}

SoakStatus SoakDesk::status_here()
{
    return { run_.state(), run_.app(), run_.rounds_done(), run_.apps_done(), run_.not_opened(), run_.plan(),
             run_.results(), watch_.app_names() };
}
