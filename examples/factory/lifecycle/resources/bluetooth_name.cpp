/**
 * @file  bluetooth_name.cpp
 * @brief The watch's one Bluetooth name (bluetooth_resource.h): board name + the MAC's last
 *        three bytes, short enough for an active scan response.
 */
#include "bluetooth_resource.h"

#include "../../hal_interface.h"

#include <stdint.h>
#include <stdio.h>

#if defined(ARDUINO_T_LORA_PAGER)
#define BLUETOOTH_BOARD_NAME "T-LoRa-Pager"
#elif defined(ARDUINO_T_DECK_V2)
#define BLUETOOTH_BOARD_NAME "T-Deck-V2"
#elif defined(ARDUINO_T_DECK)
#define BLUETOOTH_BOARD_NAME "T-Deck"
#elif defined(ARDUINO_T_WATCH_S3_ULTRA)
#define BLUETOOTH_BOARD_NAME "T-Watch-Ultra"
#elif defined(ARDUINO_T_WATCH_S3)
#define BLUETOOTH_BOARD_NAME "T-Watch-S3"
#elif defined(ARDUINO_TWATCH_2020_V3)
#define BLUETOOTH_BOARD_NAME "T-Watch-2020-V3"
#elif defined(ARDUINO_TWATCH_BASE)
#define BLUETOOTH_BOARD_NAME "T-Watch"
#else
#define BLUETOOTH_BOARD_NAME "BLE-HID"
#endif

void bluetooth_device_name(char *out, size_t len)
{
    if (!out || len == 0) return;
    uint8_t mac[6] = {};
    if (hw_get_mac(mac)) {
        snprintf(out, len, "%s-%02X%02X%02X", BLUETOOTH_BOARD_NAME, (unsigned)mac[3],
                 (unsigned)mac[4], (unsigned)mac[5]);
    } else {
        snprintf(out, len, "%s", BLUETOOTH_BOARD_NAME);
    }
}
