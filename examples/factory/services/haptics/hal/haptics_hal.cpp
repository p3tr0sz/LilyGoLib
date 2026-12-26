/**
 * @file  haptics_hal.cpp
 * @brief The one object behind haptics(), with its choices in settings.json, which hal_interface.cpp writes.
 */
#include "../shared_haptics.h"

#include "hal_interface.h"
#include "services/board/board.h"

#include <new>

namespace {

class SettingsFile final : public HapticStore {
public:
    bool save_tap_effect(uint8_t effect) override
    {
        return is_written([effect] { return hw_save_haptic_effect(effect); });
    }
    bool save_switch(bool is_on) override
    {
        return is_written([is_on] { return hw_save_watch_haptics(is_on); });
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

SharedHaptics &shared_haptics()
{
    static SettingsFile file;
    static SharedHaptics shared(haptic_motor(), file);
    return shared;
}

}   // namespace

Haptics &haptics()
{
    return shared_haptics();
}

void start_haptics(const SavedHaptics &saved)
{
    /* Without the switch in Settings a person could not switch vibration on again. */
    shared_haptics().start({ saved.tap_effect, saved.is_on || !FACTORY_WATCH_UI });
}
