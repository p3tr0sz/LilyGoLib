/**
 * @file  hardware.h
 * @brief FACTORY_HAS_*: what each board has. The variants of Arduino-ESP32 (pins_arduino.h) are the
 *        source for released boards; this adds what they do not say. Included by board.h only.
 */
#pragma once

#ifdef ARDUINO
#include <pins_arduino.h>
#endif

#if defined(ARDUINO_LILYGO_LORA_SX1262) || defined(ARDUINO_LILYGO_LORA_SX1280) || \
    defined(ARDUINO_LILYGO_LORA_CC1101) || defined(ARDUINO_LILYGO_LORA_LR1121) || \
    defined(ARDUINO_LILYGO_LORA_SI4432)
#define FACTORY_HAS_RADIO_MODULE       1
#else
#define FACTORY_HAS_RADIO_MODULE       0
#endif

#ifndef FACTORY_HAS_AUDIO_CODEC
#if defined(USING_AUDIO_CODEC) || defined(USING_ES7210)
#define FACTORY_HAS_AUDIO_CODEC        1
#else
#define FACTORY_HAS_AUDIO_CODEC        0
#endif
#endif

#ifndef FACTORY_HAS_AUDIO_OUT
#if defined(USING_AUDIO_CODEC) || defined(USING_PCM_AMPLIFIER) || defined(ARDUINO_TWATCH_2020_V3) || \
    defined(ARDUINO_T_WATCH_S3) || defined(ARDUINO_T_WATCH_S3_ULTRA) || defined(ARDUINO_T_LORA_PAGER) || \
    defined(ARDUINO_T_DECK_V2) || defined(ARDUINO_T_DECK)
#define FACTORY_HAS_AUDIO_OUT          1
#else
#define FACTORY_HAS_AUDIO_OUT          0
#endif
#endif

#ifndef FACTORY_HAS_AUDIO_IN
#if defined(USING_AUDIO_CODEC) || defined(USING_PDM_MICROPHONE) || defined(ARDUINO_TWATCH_2020_V3) || \
    defined(ARDUINO_T_WATCH_S3) || defined(ARDUINO_T_WATCH_S3_ULTRA) || defined(ARDUINO_T_LORA_PAGER) || \
    defined(ARDUINO_T_DECK_V2) || defined(ARDUINO_T_DECK)
#define FACTORY_HAS_AUDIO_IN           1
#else
#define FACTORY_HAS_AUDIO_IN           0
#endif
#endif

#ifndef FACTORY_HAS_MICROPHONE
#define FACTORY_HAS_MICROPHONE         FACTORY_HAS_AUDIO_IN
#endif

#ifndef FACTORY_HAS_RTC
#if defined(ARDUINO_TWATCH_BASE) || defined(ARDUINO_TWATCH_2020_V3) || \
    defined(ARDUINO_T_WATCH_S3) || defined(ARDUINO_T_WATCH_S3_ULTRA) || \
    defined(ARDUINO_T_LORA_PAGER) || defined(ARDUINO_T_DECK_V2)
#define FACTORY_HAS_RTC                1
#else
#define FACTORY_HAS_RTC                0
#endif
#endif

#ifndef FACTORY_HAS_POWER_MANAGE
#if defined(USING_PMU_MANAGE) || defined(USING_PPM_MANAGE) || defined(ARDUINO_TWATCH_BASE) || \
    defined(ARDUINO_TWATCH_2020_V3) || defined(ARDUINO_T_WATCH_S3) || defined(ARDUINO_T_WATCH_S3_ULTRA) || \
    defined(ARDUINO_T_LORA_PAGER) || defined(ARDUINO_T_DECK_V2)
#define FACTORY_HAS_POWER_MANAGE       1
#else
#define FACTORY_HAS_POWER_MANAGE       0
#endif
#endif

#ifndef FACTORY_HAS_BQ_GAUGE
#if defined(ARDUINO_T_LORA_PAGER) || defined(GAUGE_CHIP_BQ27220) || \
    (defined(USING_BQ_GAUGE) && !defined(ARDUINO_T_DECK_V2))
#define FACTORY_HAS_BQ_GAUGE           1
#else
#define FACTORY_HAS_BQ_GAUGE           0
#endif
#endif

#ifndef FACTORY_HAS_AXP2602_GUAGE
#if defined(USING_AXP2602_GUAGE) || defined(T_DECK_V2_REV06) || defined(T_DECK_V2_REV07)
#define FACTORY_HAS_AXP2602_GUAGE      1
#else
#define FACTORY_HAS_AXP2602_GUAGE      0
#endif
#endif

#ifndef FACTORY_HAS_GAUGE
#if FACTORY_HAS_BQ_GAUGE || FACTORY_HAS_AXP2602_GUAGE
#define FACTORY_HAS_GAUGE              1
#else
#define FACTORY_HAS_GAUGE              0
#endif
#endif

#ifndef FACTORY_HAS_TOUCH_INPUT
#if defined(USING_TOUCHPAD) || defined(USING_INPUT_DEV_TOUCHPAD) || defined(HAS_TOUCHSCREEN) || \
    defined(ARDUINO_TWATCH_BASE) || defined(ARDUINO_TWATCH_2020_V3) || defined(ARDUINO_T_WATCH_S3) || \
    defined(ARDUINO_T_WATCH_S3_ULTRA) || defined(ARDUINO_T_DECK_V2)
#define FACTORY_HAS_TOUCH_INPUT        1
#else
#define FACTORY_HAS_TOUCH_INPUT        0
#endif
#endif

/* Smartwatch shell: watch face home, swipe-up app list, swipe-right back */
#ifndef FACTORY_WATCH_UI
#if defined(ARDUINO_T_WATCH_S3_ULTRA) && FACTORY_HAS_TOUCH_INPUT
#define FACTORY_WATCH_UI               1
#else
#define FACTORY_WATCH_UI               0
#endif
#endif

/* Web desktop server: web API v1 over Wi-Fi (docs/web-roadmap.md) */
#ifndef FACTORY_WEB
#if defined(ARDUINO_T_WATCH_S3_ULTRA)
#define FACTORY_WEB                    1
#else
#define FACTORY_WEB                    0
#endif
#endif

#ifndef FACTORY_HAS_TOUCHSCREEN
#if defined(HAS_TOUCHSCREEN)
#define FACTORY_HAS_TOUCHSCREEN        1
#else
#define FACTORY_HAS_TOUCHSCREEN        0
#endif
#endif

#ifndef FACTORY_HAS_KEYBOARD
#if defined(USING_INPUT_DEV_KEYBOARD) || defined(USING_TDECK_KEYBOARD) || \
    defined(ARDUINO_T_LORA_PAGER) || defined(ARDUINO_T_DECK_V2)
#define FACTORY_HAS_KEYBOARD           1
#else
#define FACTORY_HAS_KEYBOARD           0
#endif
#endif

#ifndef FACTORY_HAS_ROTARY
#if defined(USING_INPUT_DEV_ROTARY) || defined(ARDUINO_T_LORA_PAGER)
#define FACTORY_HAS_ROTARY             1
#else
#define FACTORY_HAS_ROTARY             0
#endif
#endif

#ifndef FACTORY_HAS_TRACKBALL
#if defined(USING_TRACKBALL) || defined(USING_TRACKBALL_V2) || defined(USING_TDECK_TRACKBALL)
#define FACTORY_HAS_TRACKBALL          1
#else
#define FACTORY_HAS_TRACKBALL          0
#endif
#endif

#ifndef FACTORY_HAS_SD
#if defined(HAS_SD_CARD_SOCKET) || defined(ARDUINO_TWATCH_BASE) || defined(ARDUINO_T_WATCH_S3_ULTRA) || \
    defined(ARDUINO_T_LORA_PAGER) || defined(ARDUINO_T_DECK_V2)
#define FACTORY_HAS_SD                 1
#else
#define FACTORY_HAS_SD                 0
#endif
#endif

#ifndef FACTORY_HAS_GPS
#if defined(ARDUINO_T_WATCH_S3) || defined(ARDUINO_T_WATCH_S3_ULTRA) || defined(ARDUINO_T_LORA_PAGER) || \
    defined(ARDUINO_T_DECK_V2) || defined(ARDUINO_T_DECK)
#define FACTORY_HAS_GPS                1
#else
#define FACTORY_HAS_GPS                0
#endif
#endif

#ifndef FACTORY_GPS_RUNTIME_PROBE
#if defined(ARDUINO_T_WATCH_S3) || defined(ARDUINO_T_DECK)
#define FACTORY_GPS_RUNTIME_PROBE      1
#else
#define FACTORY_GPS_RUNTIME_PROBE      0
#endif
#endif

#ifndef FACTORY_HAS_RADIO
#if FACTORY_HAS_RADIO_MODULE
#define FACTORY_HAS_RADIO              1
#else
#define FACTORY_HAS_RADIO              0
#endif
#endif

#ifndef FACTORY_HAS_LORAWAN
#if (defined(ARDUINO_LILYGO_LORA_LR1121) && !defined(EXCLUDE_LORAWAN_LR1121)) || \
    (defined(ARDUINO_LILYGO_LORA_SX1262) && !defined(EXCLUDE_LORAWAN_SX1262))
#define FACTORY_HAS_LORAWAN            1
#else
#define FACTORY_HAS_LORAWAN            0
#endif
#endif

#ifndef FACTORY_HAS_CC1101_TOOL
#if defined(ARDUINO_LILYGO_LORA_CC1101)
#define FACTORY_HAS_CC1101_TOOL        1
#else
#define FACTORY_HAS_CC1101_TOOL        0
#endif
#endif

#ifndef FACTORY_HAS_NRF24
#if defined(ARDUINO_T_LORA_PAGER) && !defined(RADIOLIB_EXCLUDE_NRF24)
#define FACTORY_HAS_NRF24              1
#else
#define FACTORY_HAS_NRF24              0
#endif
#endif

#ifndef FACTORY_HAS_NFC
#if defined(USING_ST25R3916) || defined(ARDUINO_T_WATCH_S3_ULTRA) || defined(ARDUINO_T_LORA_PAGER)
#define FACTORY_HAS_NFC                1
#else
#define FACTORY_HAS_NFC                0
#endif
#endif

#ifndef FACTORY_HAS_MOTION_SENSOR
#if defined(USING_BHI260_SENSOR) || defined(USING_BMA423_SENSOR) || defined(USING_QMI8658_SENSOR) || \
    defined(ARDUINO_TWATCH_BASE) || defined(ARDUINO_TWATCH_2020_V3) || defined(ARDUINO_T_WATCH_S3) || \
    defined(ARDUINO_T_WATCH_S3_ULTRA) || defined(ARDUINO_T_LORA_PAGER) || defined(ARDUINO_T_DECK_V2)
#define FACTORY_HAS_MOTION_SENSOR      1
#else
#define FACTORY_HAS_MOTION_SENSOR      0
#endif
#endif

#ifndef FACTORY_HAS_BHI260
#if defined(USING_BHI260_SENSOR) || defined(ARDUINO_T_WATCH_S3_ULTRA) || defined(ARDUINO_T_LORA_PAGER) || \
    defined(ARDUINO_T_DECK_V2)
#define FACTORY_HAS_BHI260             1
#else
#define FACTORY_HAS_BHI260             0
#endif
#endif

#ifndef FACTORY_HAS_BMA423
#if defined(USING_BMA423_SENSOR) || defined(ARDUINO_TWATCH_BASE) || defined(ARDUINO_TWATCH_2020_V3) || \
    defined(ARDUINO_T_WATCH_S3)
#define FACTORY_HAS_BMA423             1
#else
#define FACTORY_HAS_BMA423             0
#endif
#endif

#ifndef FACTORY_HAS_QMI8658
#if defined(USING_QMI8658_SENSOR)
#define FACTORY_HAS_QMI8658            1
#else
#define FACTORY_HAS_QMI8658            0
#endif
#endif

#ifndef FACTORY_HAS_ENV_SENSOR
#if defined(USING_BME280)
#define FACTORY_HAS_ENV_SENSOR         1
#else
#define FACTORY_HAS_ENV_SENSOR         0
#endif
#endif

#ifndef FACTORY_HAS_COMPASS
#if defined(USING_MAG_COMPASS) || defined(USING_MAG_QMC5883) || defined(USING_MAG_QMC6309)
#define FACTORY_HAS_COMPASS            1
#else
#define FACTORY_HAS_COMPASS            0
#endif
#endif

#ifndef FACTORY_HAS_I2C
#if defined(HAS_I2C_INTERFACE) || defined(SDA) || defined(ARDUINO_TWATCH_BASE) || defined(ARDUINO_TWATCH_2020_V3) || \
    defined(ARDUINO_T_WATCH_S3) || defined(ARDUINO_T_WATCH_S3_ULTRA) || defined(ARDUINO_T_LORA_PAGER) || \
    defined(ARDUINO_T_DECK_V2) || defined(ARDUINO_T_DECK)
#define FACTORY_HAS_I2C                1
#else
#define FACTORY_HAS_I2C                0
#endif
#endif

#ifndef FACTORY_HAS_SPI
#if defined(HAS_SPI_INTERFACE) || FACTORY_HAS_RADIO || FACTORY_HAS_SD || defined(ARDUINO_T_LORA_PAGER) || \
    defined(ARDUINO_T_WATCH_S3_ULTRA) || defined(ARDUINO_T_DECK_V2)
#define FACTORY_HAS_SPI                1
#else
#define FACTORY_HAS_SPI                0
#endif
#endif

#ifndef FACTORY_HAS_IR_TX
#if defined(USING_IR_REMOTE) || defined(ARDUINO_TWATCH_2020_V3) || defined(ARDUINO_T_WATCH_S3) || \
    defined(USING_IR_TRANSMITTER)
#define FACTORY_HAS_IR_TX              1
#else
#define FACTORY_HAS_IR_TX              0
#endif
#endif

#ifndef FACTORY_HAS_IR_RX
#if defined(USING_IR_RECEIVER)
#define FACTORY_HAS_IR_RX              1
#else
#define FACTORY_HAS_IR_RX              0
#endif
#endif

#ifndef FACTORY_HAS_SI4735
#if defined(USING_SI473X_RADIO)
#define FACTORY_HAS_SI4735             1
#else
#define FACTORY_HAS_SI4735             0
#endif
#endif

#ifndef FACTORY_HAS_EXPANDER
#if defined(USING_XL9555_EXPANDS) || defined(USING_MCU_EXPANDS) || defined(USING_TCA8418_EXPANDS)
#define FACTORY_HAS_EXPANDER           1
#else
#define FACTORY_HAS_EXPANDER           0
#endif
#endif

#ifndef FACTORY_HAS_USB_RF_SWITCH
#if defined(HAS_USB_RF_SWITCH) || defined(ARDUINO_T_WATCH_S3_ULTRA)
#define FACTORY_HAS_USB_RF_SWITCH      1
#else
#define FACTORY_HAS_USB_RF_SWITCH      0
#endif
#endif

#ifndef FACTORY_HAS_LED_INDICATOR
#if defined(USING_LED_INDICATOR)
#define FACTORY_HAS_LED_INDICATOR      1
#else
#define FACTORY_HAS_LED_INDICATOR      0
#endif
#endif

#ifndef FACTORY_HAS_USB_MSC
#if FACTORY_HAS_SD && (defined(ARDUINO_T_WATCH_S3_ULTRA) || defined(ARDUINO_T_LORA_PAGER) || \
    defined(ARDUINO_T_DECK_V2) || defined(ARDUINO_T_DECK))
#define FACTORY_HAS_USB_MSC            1
#else
#define FACTORY_HAS_USB_MSC            0
#endif
#endif

#ifndef FACTORY_HAS_HAPTIC_DRV
#if defined(USING_DRV2605) || defined(ARDUINO_T_WATCH_S3) || \
    defined(ARDUINO_T_WATCH_S3_ULTRA) || defined(ARDUINO_T_LORA_PAGER) || defined(ARDUINO_T_DECK_V2)
#define FACTORY_HAS_HAPTIC_DRV         1
#else
#define FACTORY_HAS_HAPTIC_DRV         0
#endif
#endif

#ifndef FACTORY_HAS_HAPTIC_FEEDBACK
#if FACTORY_HAS_HAPTIC_DRV || defined(ARDUINO_TWATCH_2020_V3)
#define FACTORY_HAS_HAPTIC_FEEDBACK    1
#else
#define FACTORY_HAS_HAPTIC_FEEDBACK    0
#endif
#endif

#ifndef FACTORY_HAS_NES
#if defined(ARDUINO_T_LORA_PAGER) || defined(ARDUINO_T_DECK_V2)
#define FACTORY_HAS_NES                1
#else
#define FACTORY_HAS_NES                0
#endif
#endif
