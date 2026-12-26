/**
 * @file  board_lock.h
 * @brief The one lock around what the board's parts share: the buses, the card, the sound chip and LVGL. The UI thread
 *        holds it for every round of its loop; other threads take it around one short access, for example one read
 *        of a file. Recursive: the thread that holds it may take it again.
 *
 * While the UI thread waits for another thread it gives the lock back (core/lifecycle/lock_break.h), in the middle of an
 * LVGL event. So **another thread that has the lock must touch neither LVGL nor anything that belongs to the UI
 * thread**: for that it hands the UI thread a job (core/lifecycle/ui_job_queue.h).
 */
#pragma once

#include "core/lifecycle/lock_break.h"

void board_lock_create(void);       /* first of all in setup(); until then taking and giving do nothing */
void board_lock_take(void);
void board_lock_give(void);         /* only by the thread that holds it */

extern const RecursiveLock board_lock;                  /* for a LockBreak */
