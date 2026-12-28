/**
 * @file  ring_wiring.h
 * @brief Connects the clock service and its ring page (shell/ring_page.h) to the display and the notifications.
 */
#pragma once

#include <cstdint>

void ring_page_start();             /* once, when the shell stands: from now on timer and alarms ring */
bool is_ring_page_open();
uint32_t ring_next_wake_ms();       /* for light sleep; 0: nothing is due, 1: something is already */
