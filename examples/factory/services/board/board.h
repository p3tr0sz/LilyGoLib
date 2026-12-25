/**
 * @file  board.h
 * @brief What this board has: the build's switches (hardware.h, left_out.h) and the questions only
 *        the running watch can answer. Hardware libraries stay out of here: board.cpp asks them.
 */
#pragma once

#include "hardware.h"
#include "left_out.h"

bool board_has_sd_storage();
bool board_has_external_i2c();
bool board_has_keyboard();
bool board_has_lora_radio();
bool board_has_vibration_motor();
bool board_has_nfc_reader();        /* one attached to the I2C bus */
