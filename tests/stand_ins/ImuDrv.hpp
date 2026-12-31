/**
 * @file  ImuDrv.hpp
 * @brief What src/sensor/Bhi260Signal.cpp needs of SensorLib, for its host test.
 */
#pragma once

#include "Arduino.h"

struct bhy2_dev {
    uint8_t event_size[256];        /* of each kind of entry in the queue. 0: the chip did not name it */
};
constexpr int8_t BHY2_OK = 0;
constexpr uint8_t BHY2_ICTL_DISABLE_STATUS_FIFO = 0x04;

inline int8_t bhy2_get_host_interrupt_ctrl(uint8_t *setting, bhy2_dev *)
{
    *setting = stand_in_board.interrupt_setting;
    return stand_in_board.setting_result;
}

inline int8_t bhy2_set_host_interrupt_ctrl(uint8_t setting, bhy2_dev *)
{
    stand_in_board.interrupt_setting = setting;
    stand_in_board.steps += "setting ";
    return stand_in_board.setting_result;
}

class SensorBHI260AP {
public:
    bhy2_dev *getDev() { return &dev_; }
    bool update()
    {
        reads++;
        return !fails;
    }
    const char *getError() { return "API:I/O error\nSensor:No error\n"; }     /* with its two lines */

    bool fails = false;
    int reads = 0;

private:
    bhy2_dev dev_ = {};
};
