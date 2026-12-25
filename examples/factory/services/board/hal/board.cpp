/**
 * @file  board.cpp
 * @brief The questions of board.h, answered by the old hardware layer until it is split up.
 */
#include "services/board/board.h"

#include "hal_interface.h"
#ifdef ARDUINO
#include <LilyGoLib.h>
#endif

bool board_has_sd_storage()
{
#ifdef ARDUINO
    return instance.getCapability().hasSd && !(instance.getDeviceProbe() & HW_SD_UNAVAILABLE);
#else
    return FACTORY_HAS_SD;
#endif
}

bool board_has_external_i2c()
{
#ifdef ARDUINO
    return instance.getCapability().hasExternalI2c;
#else
    return true;
#endif
}

bool board_has_keyboard()
{
    return hw_has_keyboard();
}

bool board_has_lora_radio()
{
    return hw_has_lora_hardware();
}

bool board_has_vibration_motor()
{
    return hw_get_device_online() & HW_DRV_ONLINE;
}

bool board_has_nfc_reader()
{
    return hw_get_device_online() & HW_NFC_ONLINE;
}
