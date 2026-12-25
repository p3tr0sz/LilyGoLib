/* A board with every part an app can ask for. In the place of the variant's pins_arduino.h, so that the
 * app table (run_app_table_host_test.sh) sees every app that a board can have, not only the simulator's. */
#pragma once

#define ARDUINO_TWATCH_BASE
#define HAS_SD_CARD_SOCKET
#define USING_AUDIO_CODEC
#define USING_BHI260_SENSOR
#define USING_DRV2605
#define USING_INPUT_DEV_KEYBOARD
#define USING_IR_RECEIVER
#define USING_IR_REMOTE
#define USING_MAG_COMPASS
#define USING_SI473X_RADIO
#define USING_ST25R3916
#define USING_TRACKBALL
