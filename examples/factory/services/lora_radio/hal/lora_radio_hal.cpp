/**
 * @file  lora_radio_hal.cpp
 * @brief The one LoRa radio of the watch, over the chip of esp/ or sim/.
 */
#include "../polled_lora_radio.h"

#include "services/board/board.h"

LoraRadio &lora_radio()
{
    static PolledLoraRadio radio(lora_chip(), milliseconds_since_start);
    return radio;
}

bool lora_radio_is_there()
{
#ifdef ARDUINO
    return board_has_lora_radio();
#else
    return true;
#endif
}
