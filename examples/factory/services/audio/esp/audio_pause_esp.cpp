/**
 * @file  audio_pause_esp.cpp
 * @brief The pause of the player task on the watch (audio_pause.h).
 */
#ifdef ARDUINO

#include "../audio_pause.h"

#include "audio_worker.h"

#include "services/board/board_lock.h"

#define LEAVE_WAIT_MS       200
#define STACK_FREED_MS      20      /* the idle task frees the stack of a task that has ended */

static bool player_left(void)
{
    const LockBreak unlocked(board_lock);           /* it closes the sound chip with this lock */
    for (uint32_t waited = 0; audio_worker_running(); waited += 5) {
        if (waited >= LEAVE_WAIT_MS) return false;
        delay(5);
    }
    delay(STACK_FREED_MS);
    return true;
}

bool audio_pause(void)
{
    audio_worker_pause();                           /* first: another task may ask for a sound right now */
    if (audio_worker_running()) hw_set_play_stop(); /* waits up to 300 ms for the end of the sound */
    if (player_left()) return true;                 /* also asked when none runs: it may be on its way out right now */
    audio_worker_resume();
    return false;
}

void audio_resume(void)
{
    audio_worker_resume();
}

#endif /* ARDUINO */
