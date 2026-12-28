/**
 * @file  steps_hal.cpp
 * @brief The one step counter, with its switch in settings.json, which hal_interface.cpp writes, and its days in steps.json.
 */
#include "../background_steps.h"
#include "../steps_file.h"

#include "hal_interface.h"
#include "hw_config.h"
#include "services/board/board.h"
#include "services/clock/clock.h"

#include <new>

namespace {

constexpr char STEPS_FILE[] = "steps.json";

class StepFiles final : public StepStore {
public:
    KeptDays days() override
    {
        std::string text;
        return hw_config_read(STEPS_FILE, text) ? days_in_steps_file(text) : KeptDays{};
    }

    bool save_days(const KeptDays &days) override
    {
        return is_written([&days] { return hw_config_write(STEPS_FILE, steps_file_text(days)); });
    }

    bool save_switch(bool is_on) override
    {
        return is_written([is_on] { return hw_save_count_steps(is_on); });
    }

private:
    /* Without memory for the text of the file nothing is written, and the old file stays. */
    template <typename Write> static bool is_written(Write write)
    {
        try {
            return write();
        } catch (const std::bad_alloc &) {
            return false;
        }
    }
};

BackgroundSteps &background_steps()
{
    static StepFiles files;
    static BackgroundSteps steps({ FACTORY_WATCH_UI && FACTORY_HAS_BHI260, step_part(), files, milliseconds_since_start,
                                   time_of_day_now });
    return steps;
}

}   // namespace

StepCounter &step_counter()
{
    return background_steps();
}

void start_step_counter(bool is_on)
{
    background_steps().start(is_on);
}
