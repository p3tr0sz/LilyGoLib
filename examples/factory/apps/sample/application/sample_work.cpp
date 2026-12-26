#include "sample_work.h"

namespace sample {

namespace {

class UntilStopped final : public TaskWork {
public:
    bool run(StopSign &stop) override { return stop.wait_for(std::chrono::hours(24)); }
};

class Failing final : public TaskWork {
public:
    bool run(StopSign &) override { return false; }
};

}   // namespace

void SampleWork::start()
{
    last_start_ = task_.start(make_work<UntilStopped>());
}

void SampleWork::start_failing()
{
    last_start_ = task_.start(make_work<Failing>());
}

const char *SampleWork::state() const
{
    switch (last_start_) {
    case TaskStart::NoMemory:   return "no memory";
    case TaskStart::LeftBehind: return "the last one still runs";
    case TaskStart::Busy:
    case TaskStart::Started:    break;
    }
    switch (task_.state()) {
    case TaskState::Idle:   return "idle";
    case TaskState::Busy:   return "busy";
    case TaskState::Done:   return "done";
    case TaskState::Failed: return "failed";
    }
    return "";
}

}   // namespace sample
