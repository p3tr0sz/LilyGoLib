#include "power.h"

#include <atomic>

namespace {

constexpr RunningWork ALL_WORK[] = { RunningWork::Update, RunningWork::Transfer, RunningWork::Recording };

std::atomic<unsigned> s_running[sizeof(ALL_WORK) / sizeof(ALL_WORK[0])];
std::atomic<unsigned> s_holders { 0 };

std::atomic<unsigned> &count_of(RunningWork work) { return s_running[static_cast<size_t>(work)]; }

}   // namespace

WorkInProgress::WorkInProgress(RunningWork work) : work_(work)
{
    count_of(work_)++;
}

WorkInProgress::~WorkInProgress()
{
    count_of(work_)--;
}

WorkSet running_work()
{
    WorkSet running;
    for (const RunningWork work : ALL_WORK) if (count_of(work) > 0) running.add(work);
    return running;
}

PowerStaysOn::PowerStaysOn(RunningWork work) : warns_(work)
{
    s_holders++;
}

PowerStaysOn::~PowerStaysOn()
{
    s_holders--;
}

bool power_may_go_off()
{
    return s_holders == 0;
}
