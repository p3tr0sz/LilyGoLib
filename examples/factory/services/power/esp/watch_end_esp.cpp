/**
 * @file  watch_end_esp.cpp
 * @brief Restarts a board, and puts it to sleep.
 */
#ifdef ARDUINO

#include "../watch_end.h"

#include "hal_interface.h"

#include <esp_system.h>

void restart_board() { esp_restart(); }
void put_board_to_sleep() { hw_sleep(); }

#endif /* ARDUINO */
