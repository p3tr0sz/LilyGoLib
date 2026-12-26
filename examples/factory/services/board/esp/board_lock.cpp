/**
 * @file  board_lock.cpp
 * @brief The board lock on the watch (board_lock.h): a recursive FreeRTOS mutex.
 */
#ifdef ARDUINO

#include "services/board/board_lock.h"

#include <assert.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

static SemaphoreHandle_t s_mutex = NULL;

static bool give_if_held(void)
{
    return s_mutex && xSemaphoreGiveRecursive(s_mutex) == pdTRUE;
}

const RecursiveLock board_lock = { board_lock_take, give_if_held };

void board_lock_create(void)
{
    s_mutex = xSemaphoreCreateRecursiveMutex();
    assert(s_mutex);
}

void board_lock_take(void)
{
    if (s_mutex) xSemaphoreTakeRecursive(s_mutex, portMAX_DELAY);
}

void board_lock_give(void)
{
    const bool was_held = give_if_held();
    assert((was_held || !s_mutex) && "the board lock was given back by a thread that does not hold it");
    (void)was_held;
}

#endif /* ARDUINO */
