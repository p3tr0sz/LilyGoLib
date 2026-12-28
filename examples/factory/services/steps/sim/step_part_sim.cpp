/**
 * @file  step_part_sim.cpp
 * @brief A sensor that counts the steps of walk_in_simulator().
 */
#ifndef ARDUINO

#include "../step_part.h"
#include "../steps.h"

namespace {

class SimulatedSteps final : public StepPart {
public:
    bool is_ready() override { return true; }

    bool switch_on(StepListener &listener) override
    {
        listener_ = &listener;
        listener_->steps_reported({ total_, 0 });
        return true;
    }

    void switch_off() override { listener_ = nullptr; }
    bool read_queue() override { return true; }

    void walk(uint32_t steps)
    {
        if (!listener_) return;
        total_ += steps;
        listener_->steps_reported({ total_, 0 });
    }

private:
    StepListener *listener_ = nullptr;
    uint32_t total_ = 0;
};

SimulatedSteps &simulated_steps()
{
    static SimulatedSteps steps;
    return steps;
}

}   // namespace

StepPart &step_part()
{
    return simulated_steps();
}

void walk_in_simulator(uint32_t steps)
{
    simulated_steps().walk(steps);
}

#endif /* !ARDUINO */
