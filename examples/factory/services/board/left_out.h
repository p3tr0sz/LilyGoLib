/**
 * @file  left_out.h
 * @brief EXCLUDE_*: the apps a build leaves out, because the board lacks the hardware, the library is
 *        not installed or a build flag says so. Included by board.h only.
 */
#pragma once

#include "hardware.h"

#ifdef ARDUINO
#include <esp_arduino_version.h>
#include <sdkconfig.h>
#endif

#if !FACTORY_HAS_AUDIO_OUT
#ifndef EXCLUDE_AUDIO_PLAYER
#define EXCLUDE_AUDIO_PLAYER
#endif
#endif

#if !FACTORY_HAS_AUDIO_IN
#ifndef EXCLUDE_AUDIO_RECORDER
#define EXCLUDE_AUDIO_RECORDER
#endif
#endif

#if !FACTORY_HAS_MICROPHONE
#ifndef EXCLUDE_MICROPHONE
#define EXCLUDE_MICROPHONE
#endif
#endif

#if !FACTORY_HAS_SD
#ifndef EXCLUDE_SD_APPS
#define EXCLUDE_SD_APPS
#endif
#ifndef EXCLUDE_SD_MANAGER
#define EXCLUDE_SD_MANAGER
#endif
#endif

#if !FACTORY_HAS_GPS
#ifndef EXCLUDE_GPS
#define EXCLUDE_GPS
#endif
#endif

#if !FACTORY_HAS_RADIO
#ifndef EXCLUDE_LORA
#define EXCLUDE_LORA
#endif
#endif

#if !FACTORY_HAS_LORAWAN
#ifndef EXCLUDE_LORAWAN
#define EXCLUDE_LORAWAN
#endif
#endif

#if !FACTORY_HAS_CC1101_TOOL
#ifndef EXCLUDE_CC1101_TOOL
#define EXCLUDE_CC1101_TOOL
#endif
#endif

#if !FACTORY_HAS_NFC
#ifndef EXCLUDE_NFC
#define EXCLUDE_NFC
#endif
#ifndef EXCLUDE_NFC_EMULATION
#define EXCLUDE_NFC_EMULATION
#endif
#endif

#if !FACTORY_HAS_IR_TX
#ifndef EXCLUDE_IR_REMOTE
#define EXCLUDE_IR_REMOTE
#endif
#endif

#if !FACTORY_HAS_IR_RX || !FACTORY_HAS_SD
#ifndef EXCLUDE_IR_RECORDER
#define EXCLUDE_IR_RECORDER
#endif
#endif

#if !FACTORY_HAS_IR_TX || !FACTORY_HAS_SD
#ifndef EXCLUDE_IR_PLAYER
#define EXCLUDE_IR_PLAYER
#endif
#endif

#if !FACTORY_HAS_IR_TX || !FACTORY_HAS_IR_RX || !FACTORY_HAS_SD
#ifndef EXCLUDE_IR_UNIVERSAL
#define EXCLUDE_IR_UNIVERSAL
#endif
#endif

#if !FACTORY_HAS_AUDIO_CODEC
#ifndef EXCLUDE_I2S_TEST
#define EXCLUDE_I2S_TEST
#endif
#endif

#if !FACTORY_HAS_NRF24 || !FACTORY_HAS_SPI
#ifndef EXCLUDE_NRF24
#define EXCLUDE_NRF24
#endif
#endif

#if !FACTORY_HAS_SI4735
#ifndef EXCLUDE_SI4735_RADIO_WF
#define EXCLUDE_SI4735_RADIO_WF
#endif
#endif

#if !FACTORY_HAS_COMPASS
#ifndef EXCLUDE_COMPASS
#define EXCLUDE_COMPASS
#endif
#endif

#if !FACTORY_HAS_KEYBOARD
#ifndef EXCLUDE_KEYBOARD
#define EXCLUDE_KEYBOARD
#endif
#endif

#if !FACTORY_HAS_TRACKBALL
#ifndef EXCLUDE_TRACKBALL
#define EXCLUDE_TRACKBALL
#endif
#endif

#if !FACTORY_HAS_KEYBOARD && !FACTORY_HAS_TRACKBALL
#ifndef EXCLUDE_BLE_HID
#define EXCLUDE_BLE_HID
#endif
#endif

#if !FACTORY_HAS_MOTION_SENSOR
#ifndef EXCLUDE_IMU
#define EXCLUDE_IMU
#endif
#endif

#if !FACTORY_HAS_MOTION_SENSOR || !FACTORY_HAS_SD
#ifndef EXCLUDE_SENSOR_LOGGER
#define EXCLUDE_SENSOR_LOGGER
#endif
#endif

#if !FACTORY_HAS_GPS || !FACTORY_HAS_SD
#ifndef EXCLUDE_TRACK_LOGGER
#define EXCLUDE_TRACK_LOGGER
#endif
#endif

#if !FACTORY_HAS_I2C
#ifndef EXCLUDE_INA219
#define EXCLUDE_INA219
#endif
#ifndef EXCLUDE_THERMAL
#define EXCLUDE_THERMAL
#endif
#endif

#if !FACTORY_HAS_HAPTIC_DRV
#ifndef EXCLUDE_DRV2605
#define EXCLUDE_DRV2605
#endif
#endif

#if !FACTORY_HAS_USB_MSC
#ifndef EXCLUDE_USB_DISK
#define EXCLUDE_USB_DISK
#endif
#ifndef EXCLUDE_BAD_USB
#define EXCLUDE_BAD_USB
#endif
#endif

#if !FACTORY_HAS_NES
#ifndef EXCLUDE_NES
#define EXCLUDE_NES
#endif
#endif

#if defined(ARDUINO_T_DECK)
#ifndef EXCLUDE_WALKIE
#define EXCLUDE_WALKIE
#endif
#endif

/* ESP-NOW voice: needs the watch's radio, its codec libraries and a core older than 4.0. */
#ifndef EXCLUDE_WALKIE
#if !defined(ARDUINO)
#define EXCLUDE_WALKIE
#elif ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(4, 0, 0)
#define EXCLUDE_WALKIE
#elif !(defined(LILYGO_FACTORY_ENABLE_WALKIE) && LILYGO_FACTORY_ENABLE_WALKIE) && \
    !(__has_include(<PCMFlow.h>) && __has_include(<PCMFlowG722.h>))
#define EXCLUDE_WALKIE
#endif
#endif

#if !(defined(LILYGO_FACTORY_ENABLE_INA219) && LILYGO_FACTORY_ENABLE_INA219) && \
    !(defined(ARDUINO) && __has_include(<Wire.h>) && __has_include(<Adafruit_INA219.h>))
#ifndef EXCLUDE_INA219
#define EXCLUDE_INA219
#endif
#endif

/* Can the watch be a USB device of its own choosing (disk, keyboard)? */
#ifndef FACTORY_HAS_USB_DEVICE
#if defined(CONFIG_IDF_TARGET_ESP32S3) && !ARDUINO_USB_MODE
#define FACTORY_HAS_USB_DEVICE         1
#else
#define FACTORY_HAS_USB_DEVICE         0
#endif
#endif
