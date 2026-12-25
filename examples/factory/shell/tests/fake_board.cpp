#if defined(LIFECYCLE_HOST_TEST)
/* The board of the app list tests: everything that can be asked for is there. */
#include "services/board/board.h"

bool board_has_sd_storage() { return true; }
bool board_has_external_i2c() { return true; }
bool board_has_keyboard() { return true; }
bool board_has_lora_radio() { return true; }
bool board_has_vibration_motor() { return true; }
bool board_has_nfc_reader() { return true; }
bool ui_max30102_probe();
bool ui_max30102_probe() { return true; }
#endif
