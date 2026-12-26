#if defined(AUDIO_PLAYER_HOST_TEST)
/**
 * @file  fake_freertos.cpp
 * @brief FreeRTOS over threads (fake_freertos.h).
 */
#include "fake_freertos.h"

#include <assert.h>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <string.h>
#include <thread>
#include <vector>

using std::chrono::milliseconds;

struct FakeQueue {
    const size_t length, item_size;
    std::mutex mutex;
    std::condition_variable filled;
    std::deque<std::vector<uint8_t>> items;
};

QueueHandle_t xQueueCreate(UBaseType_t length, UBaseType_t item_size)
{
    return new FakeQueue{ length, item_size, {}, {}, {} };
}

BaseType_t xQueueSend(QueueHandle_t queue, const void *item, TickType_t)
{
    std::lock_guard<std::mutex> lock(queue->mutex);
    if (queue->items.size() >= queue->length) return pdFALSE;
    const uint8_t *bytes = static_cast<const uint8_t *>(item);
    queue->items.emplace_back(bytes, bytes + queue->item_size);
    queue->filled.notify_all();
    return pdPASS;
}

BaseType_t xQueuePeek(QueueHandle_t queue, void *item, TickType_t wait)
{
    std::unique_lock<std::mutex> lock(queue->mutex);
    if (!queue->filled.wait_for(lock, milliseconds(wait), [queue] { return !queue->items.empty(); })) return pdFALSE;
    memcpy(item, queue->items.front().data(), queue->item_size);
    return pdPASS;
}

BaseType_t xQueueReceive(QueueHandle_t queue, void *item, TickType_t)
{
    std::lock_guard<std::mutex> lock(queue->mutex);
    if (queue->items.empty()) return pdFALSE;
    memcpy(item, queue->items.front().data(), queue->item_size);
    queue->items.pop_front();
    return pdPASS;
}

UBaseType_t uxQueueMessagesWaiting(QueueHandle_t queue)
{
    std::lock_guard<std::mutex> lock(queue->mutex);
    return static_cast<UBaseType_t>(queue->items.size());
}

BaseType_t xQueueReset(QueueHandle_t queue)
{
    std::lock_guard<std::mutex> lock(queue->mutex);
    queue->items.clear();
    return pdPASS;
}

struct FakeMutex {
    std::recursive_mutex mutex;
    std::atomic<std::thread::id> holder{};
    int times_held = 0;                         /* only the holder uses it */
};

SemaphoreHandle_t xSemaphoreCreateRecursiveMutex(void)
{
    return new FakeMutex;
}

BaseType_t xSemaphoreTakeRecursive(SemaphoreHandle_t mutex, TickType_t)
{
    mutex->mutex.lock();
    mutex->holder = std::this_thread::get_id();
    mutex->times_held++;
    return pdTRUE;
}

BaseType_t xSemaphoreGiveRecursive(SemaphoreHandle_t mutex)
{
    if (mutex->holder.load() != std::this_thread::get_id()) return pdFALSE;
    if (--mutex->times_held == 0) mutex->holder = std::thread::id();
    mutex->mutex.unlock();
    return pdTRUE;
}

SemaphoreHandle_t xSemaphoreCreateMutex(void)
{
    return xSemaphoreCreateRecursiveMutex();
}

BaseType_t xSemaphoreTake(SemaphoreHandle_t mutex, TickType_t wait)
{
    return xSemaphoreTakeRecursive(mutex, wait);
}

BaseType_t xSemaphoreGive(SemaphoreHandle_t mutex)
{
    return xSemaphoreGiveRecursive(mutex);
}

static std::vector<std::thread> s_tasks;        /* the test's thread starts and joins them */

BaseType_t xTaskCreate(TaskFunction_t function, const char *, uint32_t, void *argument, UBaseType_t, TaskHandle_t *task)
{
    s_tasks.emplace_back(function, argument);
    *task = &s_tasks;
    return pdPASS;
}

void vTaskDelete(TaskHandle_t task)
{
    assert(!task && "a thread can only end by itself");
    (void)task;
}

void fake_tasks_join(void)
{
    for (std::thread &task : s_tasks) task.join();
    s_tasks.clear();
}

static std::atomic<uint32_t> s_now_ms{0};
static constexpr int REAL_MS_FOR_ONE = 5;

void delay(uint32_t ms)
{
    std::this_thread::sleep_for(milliseconds(ms * REAL_MS_FOR_ONE));
    s_now_ms += ms;
}

uint32_t millis(void)
{
    return s_now_ms;
}

#endif /* AUDIO_PLAYER_HOST_TEST */
