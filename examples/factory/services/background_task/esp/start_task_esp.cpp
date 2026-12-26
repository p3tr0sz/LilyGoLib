/**
 * @file  start_task_esp.cpp
 * @brief A FreeRTOS task (start_task.h).
 */
#ifdef ARDUINO

#include "services/background_task/start_task.h"

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <memory>
#include <new>

namespace {

constexpr UBaseType_t PRIORITY = 1;     /* as the UI, and below Wi-Fi and Bluetooth */
constexpr BaseType_t CORE = 0;          /* the UI has core 1 to itself */

struct Start {
    void (*body)(void *);
    void *argument;
};

void task(void *start)
{
    const Start given = *static_cast<Start *>(start);
    delete static_cast<Start *>(start);
    given.body(given.argument);
    vTaskDelete(NULL);                  /* the idle task frees the stack, within a few ms */
}

}   // namespace

bool start_task(const char *name, size_t stack_bytes, void (*body)(void *argument), void *argument)
{
    std::unique_ptr<Start> start(new (std::nothrow) Start{ body, argument });
    if (!start || xTaskCreatePinnedToCore(task, name, stack_bytes, start.get(), PRIORITY, NULL, CORE) != pdPASS) {
        return false;
    }
    start.release();                    /* the task has it */
    return true;
}

#endif /* ARDUINO */
