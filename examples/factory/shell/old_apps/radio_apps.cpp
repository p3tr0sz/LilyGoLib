/**
 * @file  radio_apps.cpp
 * @brief LoRa, sub-GHz, 2.4 GHz and broadcast radio apps that are not rewritten yet (old_app.h).
 */
#include "old_app.h"

#include "services/board/board.h"

LV_IMG_DECLARE(img_radio);
LV_IMG_DECLARE(img_led);
LV_IMG_DECLARE(img_si4735);
LV_IMG_DECLARE(img_lorawan);
LV_IMG_DECLARE(img_walkie);

/* core/lifecycle/watch_parts.h: what the app holds while it is open. */
extern const app_resource_t *const recording_app_resources[];
extern const app_resource_t *const fm_radio_app_resources[];
extern const app_resource_t *const lora_app_resources[];

extern const AppDescription nrf24_app,
    mi_light_bar_app,
    fm_radio_app,
    sub_ghz_app,
    lora_hub_app,
    lorawan_app,
    walkie_talkie_app;

#if defined(EXCLUDE_NRF24)
static constexpr OldAppCode nrf24_code = LEFT_OUT;
#else
extern app_t ui_nrf24_main;
static constexpr OldAppCode nrf24_code = built_in<ui_nrf24_main>();
#endif
constexpr AppDescription nrf24_app = old_app(
    "nrf24", "NRF24",
    "Scan and transmit on 2.4 GHz with the nRF24L01 radio.",
    AppCategory::RF, &img_radio, nrf24_code);

#if !defined(ARDUINO_T_LORA_PAGER) || defined(EXCLUDE_NRF24)
static constexpr OldAppCode mi_light_bar_code = LEFT_OUT;
#else
extern app_t ui_xiaomi_lightbar_main;
static constexpr OldAppCode mi_light_bar_code = built_in<ui_xiaomi_lightbar_main>();
#endif
constexpr AppDescription mi_light_bar_app = old_app(
    "mi-light-bar", "Mi Light Bar",
    "Control a Xiaomi monitor light bar over the radio.",
    AppCategory::Tools, &img_led, mi_light_bar_code);

#if defined(EXCLUDE_SI4735_RADIO_WF)
static constexpr OldAppCode fm_radio_code = LEFT_OUT;
#else
extern app_t ui_si4735_radio_wf_main;
static constexpr OldAppCode fm_radio_code = built_in<ui_si4735_radio_wf_main>(nullptr, fm_radio_app_resources);
#endif
constexpr AppDescription fm_radio_app = old_app(
    "fm-radio", "Radio",
    "Tune FM/AM broadcast radio with the Si4735 receiver.",
    AppCategory::Media, &img_si4735, fm_radio_code);

#if defined(EXCLUDE_LORA) || defined(EXCLUDE_CC1101_TOOL)
static constexpr OldAppCode sub_ghz_code = LEFT_OUT;
#else
extern app_t ui_cc1101_tool_main;
static constexpr OldAppCode sub_ghz_code = built_in<ui_cc1101_tool_main>(board_has_lora_radio, lora_app_resources);
#endif
constexpr AppDescription sub_ghz_app = old_app(
    "sub-ghz", "Sub-G",
    "Capture and replay sub-GHz signals with the CC1101 radio.",
    AppCategory::RF, &img_radio, sub_ghz_code);

#if defined(EXCLUDE_LORA) || !defined(EXCLUDE_CC1101_TOOL)
static constexpr OldAppCode lora_hub_code = LEFT_OUT;
#else
extern app_t ui_lora_hub_main;
static constexpr OldAppCode lora_hub_code = built_in<ui_lora_hub_main>(board_has_lora_radio, lora_app_resources);
#endif
constexpr AppDescription lora_hub_app = old_app(
    "lora-hub", "LoRa Hub",
    "Send and receive LoRa packets and set the radio parameters.",
    AppCategory::RF, &img_radio, lora_hub_code);

#if defined(EXCLUDE_LORA) || defined(EXCLUDE_LORAWAN)
static constexpr OldAppCode lorawan_code = LEFT_OUT;
#else
extern app_t ui_lorawan_lr1121_main;
static constexpr OldAppCode lorawan_code = built_in<ui_lorawan_lr1121_main>(board_has_lora_radio, lora_app_resources);
#endif
constexpr AppDescription lorawan_app = old_app(
    "lorawan", "LoRaWAN",
    "Join a LoRaWAN network and send uplink messages.",
    AppCategory::RF, &img_lorawan, lorawan_code);

#if defined(EXCLUDE_LORA) || defined(EXCLUDE_WALKIE)
static constexpr OldAppCode walkie_talkie_code = LEFT_OUT;
#else
extern app_t ui_walkie_main;
static constexpr OldAppCode walkie_talkie_code = built_in<ui_walkie_main>(nullptr, recording_app_resources);
#endif
constexpr AppDescription walkie_talkie_app = old_app(
    "walkie-talkie", "Walkie Talkie",
    "Push-to-talk voice between two watches over ESP-NOW.",
    AppCategory::RF, &img_walkie, walkie_talkie_code);
