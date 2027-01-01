/**
 * @file      RadioSleep.cpp
 */
#include "RadioSleep.h"

#include <algorithm>

bool RadioSleep::run(uint32_t forMs)
{
    const uint64_t beganMs = board_.nowMs();
    while (true) {
        const uint64_t sleptMs = board_.nowMs() - beganMs;
        if (forMs != FOR_EVER && sleptMs >= forMs) return true;
        const uint32_t leftMs = forMs == FOR_EVER ? RadioSleepBoard::WITHOUT_TIMER : static_cast<uint32_t>(forMs - sleptMs);
        if (!board_.isRadioNeeded()) {      /* any more: nothing but a person or the end of the time wakes it */
            board_.turnRadioOff();
            return board_.sleep(leftMs) != WokenBy::Nobody;
        }
        const WokenBy wokenBy = sleepWithRadioOn(leftMs);
        if (wokenBy != WokenBy::RadioOrTimer) return wokenBy == WokenBy::Person;
        if (!board_.canSleepOn()) return true;
    }
}

WokenBy RadioSleep::sleepWithRadioOn(uint32_t leftMs)
{
    const bool wakes = board_.letRadioWake();
    const WokenBy wokenBy = board_.sleep(std::min(leftMs, wakes ? CHECKED_EVERY_MS : LOOKED_AFTER_MS));
    if (wakes) board_.letRadioWakeNoMore();
    return wokenBy;
}
