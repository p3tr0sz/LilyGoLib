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
    task_.start(std::make_shared<UntilStopped>());
}

void SampleWork::start_failing()
{
    task_.start(std::make_shared<Failing>());
}

const char *SampleWork::state() const
{
    switch (task_.state()) {
    case TaskState::Idle:   return "idle";
    case TaskState::Busy:   return "busy";
    case TaskState::Done:   return "done";
    case TaskState::Failed: return "failed";
    }
    return "";
}

}   // namespace sample
