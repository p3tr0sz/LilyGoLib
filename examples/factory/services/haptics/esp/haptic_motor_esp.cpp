/**
 * @file  haptic_motor_esp.cpp
 * @brief The motor on the watch: behind a DRV2605, which has effects, a plain one, or none.
 */
#ifdef ARDUINO

#include "../no_motor.h"

#include "services/board/board.h"

#if FACTORY_HAS_HAPTIC_FEEDBACK
#include "services/board/board_lock.h"

#include <LilyGoLib.h>
#endif

namespace {

#if FACTORY_HAS_HAPTIC_FEEDBACK
/* The driver plays the effect that was set last. The board lock keeps the two steps together; the UI thread has it
 * anyway, and every other user of the bus takes it too. The driver does nothing when its chip did not answer. */
class BoardMotor final : public HapticMotor {
public:
    void vibrate(uint8_t effect) override
    {
        board_lock_take();
#if FACTORY_HAS_HAPTIC_DRV
        instance.setHapticEffects(effect);
#else
        (void)effect;
#endif
        instance.vibrator();
        board_lock_give();
    }
};
#else
typedef NoMotor BoardMotor;
#endif

}   // namespace

HapticMotor &haptic_motor()
{
    static BoardMotor motor;
    return motor;
}

#endif /* ARDUINO */
