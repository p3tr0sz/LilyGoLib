/**
 * @file  audio_pause_sim.cpp
 * @brief The simulator has no player task to pause (audio_pause.h).
 */
#ifndef ARDUINO

#include "../audio_pause.h"

#include "core/lifecycle/refusal_switch.h"

bool audio_pause(void)
{
    return !refusal_switch_take("Player");          /* POST /api/_dev/refuse */
}

void audio_resume(void)
{
}

#endif /* !ARDUINO */
