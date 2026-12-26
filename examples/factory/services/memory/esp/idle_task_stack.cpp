/**
 * The idle tasks get a stack of 2 KB instead of the 1 KB that is fixed in the prebuilt Arduino core.
 *
 * The clean-up after deleted tasks and the frames of interrupts land on that stack. With 1 KB it ran over while Wi-Fi
 * was paused for Bluetooth ("Stack canary watchpoint triggered (IDLE0)"). The scheduler asks
 * vApplicationGetIdleTaskMemory() for the memory, once for each core; the linker sends that call here
 * (-Wl,--wrap=vApplicationGetIdleTaskMemory, support/idle_task_stack.py). Without that flag this function is never called.
 */
#ifdef ARDUINO

#include <assert.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

static const uint32_t IDLE_TASK_STACK_BYTES = 2048;

extern "C" void __wrap_vApplicationGetIdleTaskMemory(StaticTask_t **task, StackType_t **stack, uint32_t *stack_size)
{
    const uint32_t internal = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
    /* The stack first, as in the core: it grows down, and not into the task's own block. */
    *stack      = static_cast<StackType_t *>(heap_caps_malloc(IDLE_TASK_STACK_BYTES, internal));
    *task       = static_cast<StaticTask_t *>(heap_caps_malloc(sizeof(StaticTask_t), internal));
    *stack_size = IDLE_TASK_STACK_BYTES / sizeof(StackType_t);
    assert(*task && *stack);
}

#endif
