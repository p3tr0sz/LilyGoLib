/**
 * @file  hardware_test_apps.cpp
 * @brief Apps that try out a part of the board that are not rewritten yet (old_app.h).
 */
#include "old_app.h"

#include "services/board/board.h"

LV_IMG_DECLARE(img_test);
LV_IMG_DECLARE(img_scan);
LV_IMG_DECLARE(img_tools);
LV_IMG_DECLARE(img_keyboard);
LV_IMG_DECLARE(img_track);
LV_IMG_DECLARE(img_led);

extern const AppDescription display_test_app,
    i2c_scan_app,
    vibration_app,
    keyboard_app,
    trackball_app,
    led_strip_app;

extern app_t ui_factory_main;
static constexpr OldAppCode display_test_code = built_in<ui_factory_main>();
constexpr AppDescription display_test_app = old_app(
    "display-test", "Display Test",
    "Test the screen: colour fills, gradients and touch points.",
    AppCategory::Tools, &img_test, display_test_code);

extern app_t ui_i2c_scanner_main;
static constexpr OldAppCode i2c_scan_code = built_in<ui_i2c_scanner_main>();
constexpr AppDescription i2c_scan_app = old_app(
    "i2c-scan", "I2C Scanner",
    "Probe the I2C bus and list the device addresses that respond.",
    AppCategory::Tools, &img_scan, i2c_scan_code);

#if defined(EXCLUDE_DRV2605)
static constexpr OldAppCode vibration_code = LEFT_OUT;
#else
extern app_t ui_vibration_main;
static constexpr OldAppCode vibration_code = built_in<ui_vibration_main>(board_has_vibration_motor);
#endif
constexpr AppDescription vibration_app = old_app(
    "vibration", "Vibration",
    "Test the vibration-motor patterns.",
    AppCategory::Tools, &img_tools, vibration_code);

#if defined(EXCLUDE_KEYBOARD)
static constexpr OldAppCode keyboard_code = LEFT_OUT;
#else
extern app_t ui_keyboard_main;
static constexpr OldAppCode keyboard_code = built_in<ui_keyboard_main>(board_has_keyboard);
#endif
constexpr AppDescription keyboard_app = old_app(
    "keyboard", "Keyboard",
    "An on-screen keyboard for text entry.",
    AppCategory::Tools, &img_keyboard, keyboard_code);

#if defined(EXCLUDE_TRACKBALL)
static constexpr OldAppCode trackball_code = LEFT_OUT;
#else
extern app_t ui_trackball_main;
static constexpr OldAppCode trackball_code = built_in<ui_trackball_main>();
#endif
constexpr AppDescription trackball_app = old_app(
    "trackball", "Trackball",
    "Test and calibrate the trackball input.",
    AppCategory::Tools, &img_track, trackball_code);

#if !defined(ARDUINO_T_LORA_PAGER) || defined(EXCLUDE_WS2812_STRIP)
static constexpr OldAppCode led_strip_code = LEFT_OUT;
#else
/* The strip hangs on the pins of the radio module. */
static bool has_no_lora_radio()
{
    return !board_has_lora_radio();
}
extern app_t ui_ws2812_main;
static constexpr OldAppCode led_strip_code = built_in<ui_ws2812_main>(has_no_lora_radio);
#endif
constexpr AppDescription led_strip_app = old_app(
    "led-strip", "LED Strip",
    "Control an attached WS2812 LED strip: colour and effects.",
    AppCategory::Tools, &img_led, led_strip_code);
