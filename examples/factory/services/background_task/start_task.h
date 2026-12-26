/**
 * @file  start_task.h
 * @brief A task of the platform: FreeRTOS on the watch (esp/), a thread in the simulator and in the host tests (sim/).
 */
#pragma once

#include <cstddef>

/* Runs body(argument) once, on a task that is gone soon after it has returned. false: there is no memory for it, and
 * nothing runs. */
bool start_task(const char *name, size_t stack_bytes, void (*body)(void *argument), void *argument);
