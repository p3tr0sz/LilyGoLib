/**
 * @file  tcpip.h
 * @brief The box of lwIP's task, as far as loopback_revival.cpp uses it (esp_timer.h).
 */
#pragma once

#include <stdint.h>

typedef int8_t err_t;
#define ERR_OK 0
#define ERR_MEM -1

err_t tcpip_try_callback(void (*function)(void *arg), void *arg);
