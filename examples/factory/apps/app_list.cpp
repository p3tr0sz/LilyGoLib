/**
 * @file  app_list.cpp
 * @brief Every app, in the order the app list shows them until the person arranges it. An app that is
 *        left out of a build keeps its line: its own description says it is not available.
 */
#include "core/app/app_description.h"

/* As in app_list.h, for the shell. */
extern const AppDescription *const APP_LIST[];
extern const size_t APP_LIST_SIZE;

extern const AppDescription
    ir_send_app, ir_recorder_app, ir_player_app, nrf24_app, mi_light_bar_app, fm_radio_app,
    compass_app, ble_scan_app, ble_hid_app, trackball_app, nfc_app, pn532_app, nfc_card_app,
    recorder_app, display_test_app, i2c_scan_app, stopwatch_app, timer_app, alarm_app,
    clock_tools_app, qr_code_app, sd_card_app, files_app, usb_disk_app, bad_usb_app, settings_app,
    wifi_app, wifi_analyzer_app, wifi_tools_app, terminal_app, scripts_app, automation_app,
    authenticator_app, wardrive_app, help_app, wifi_sniffer_app, airspace_app, sentinel_app,
    presence_app, fido2_key_app, evil_portal_app, deauth_flood_app, beacon_spam_app, keyboard_app,
    player_app, net_radio_app, i2s_test_app, music_eyes_app, nes_app, led_strip_app, sub_ghz_app,
    lora_hub_app, lorawan_app, walkie_talkie_app, gnss_app, track_log_app, monitor_app,
    vibration_app, ina219_app, thermal_camera_app, max30102_app, power_app, microphone_app,
    motion_sensor_app, steps_app, mesh_app;

const AppDescription *const APP_LIST[] = {
    &ir_send_app,
    &ir_recorder_app,
    &ir_player_app,
    &nrf24_app,
    &mi_light_bar_app,
    &fm_radio_app,
    &compass_app,
    &ble_scan_app,
    &ble_hid_app,
    &trackball_app,
    &nfc_app,
    &pn532_app,
    &nfc_card_app,
    &recorder_app,
    &display_test_app,
    &i2c_scan_app,
    &stopwatch_app,
    &timer_app,
    &alarm_app,
    &clock_tools_app,
    &qr_code_app,
    &sd_card_app,
    &files_app,
    &usb_disk_app,
    &bad_usb_app,
    &settings_app,
    &wifi_app,
    &wifi_analyzer_app,
    &wifi_tools_app,
    &terminal_app,
    &scripts_app,
    &automation_app,
    &authenticator_app,
    &wardrive_app,
    &help_app,
    &wifi_sniffer_app,
    &airspace_app,
    &sentinel_app,
    &presence_app,
    &fido2_key_app,
    &evil_portal_app,
    &deauth_flood_app,
    &beacon_spam_app,
    &keyboard_app,
    &player_app,
    &net_radio_app,
    &i2s_test_app,
    &music_eyes_app,
    &nes_app,
    &led_strip_app,
    &sub_ghz_app,
    &lora_hub_app,
    &lorawan_app,
    &walkie_talkie_app,
    &gnss_app,
    &track_log_app,
    &monitor_app,
    &vibration_app,
    &ina219_app,
    &thermal_camera_app,
    &max30102_app,
    &power_app,
    &microphone_app,
    &motion_sensor_app,
    &steps_app,
    &mesh_app,
};

const size_t APP_LIST_SIZE = sizeof(APP_LIST) / sizeof(APP_LIST[0]);
