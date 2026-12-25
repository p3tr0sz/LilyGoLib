#if defined(LIFECYCLE_HOST_TEST)
#include "fake_board.h"

#include "services/board/board.h"

bool board_has_sd_storage() { return s_missing_part != Part::SdStorage; }
bool board_has_external_i2c() { return s_missing_part != Part::ExternalI2c; }
bool board_has_keyboard() { return s_missing_part != Part::Keyboard; }
bool board_has_lora_radio() { return s_missing_part != Part::LoraRadio; }
bool board_has_vibration_motor() { return s_missing_part != Part::VibrationMotor; }
bool board_has_nfc_reader() { return s_missing_part != Part::NfcReader; }
bool ui_max30102_probe();
bool ui_max30102_probe() { return s_missing_part != Part::PulseSensor; }
#endif
