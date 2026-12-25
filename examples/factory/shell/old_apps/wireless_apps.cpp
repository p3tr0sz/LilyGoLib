/**
 * @file  wireless_apps.cpp
 * @brief Wi-Fi, Bluetooth and NFC apps that are not rewritten yet (old_app.h).
 */
#include "old_app.h"

#include "services/board/board.h"

LV_IMG_DECLARE(img_wifi);
LV_IMG_DECLARE(img_wireless);
LV_IMG_DECLARE(img_tools);
LV_IMG_DECLARE(img_bluetooth);
LV_IMG_DECLARE(img_nfc);

/* lifecycle/resources/: what the app holds while it is open. */
extern const app_resource_t *const wifi_app_resources[];
extern const app_resource_t *const bluetooth_app_resources[];
extern const app_resource_t *const nfc_app_resources[];

extern const AppDescription wifi_app,
    wifi_analyzer_app,
    wifi_tools_app,
    ble_scan_app,
    ble_hid_app,
    nfc_app,
    pn532_app,
    nfc_card_app;

extern app_t ui_wireless_main;
static constexpr OldAppCode wifi_code = built_in<ui_wireless_main>(nullptr, wifi_app_resources);
constexpr AppDescription wifi_app = old_app(
    "wifi", "WiFi",
    "List nearby Wi-Fi access points the watch can see.",
    AppCategory::WiFi, &img_wifi, wifi_code);

#if defined(EXCLUDE_WIFI_ANALYZER)
static constexpr OldAppCode wifi_analyzer_code = LEFT_OUT;
#else
extern app_t ui_wifi_analyzer_main;
static constexpr OldAppCode wifi_analyzer_code = built_in<ui_wifi_analyzer_main>(nullptr, wifi_app_resources);
#endif
constexpr AppDescription wifi_analyzer_app = old_app(
    "wifi-analyzer", "WiFi Analyzer",
    "See how busy each Wi-Fi channel is and who is on air.",
    AppCategory::WiFi, &img_wireless, wifi_analyzer_code);

#if defined(EXCLUDE_WIFI_TOOLS)
static constexpr OldAppCode wifi_tools_code = LEFT_OUT;
#else
extern app_t ui_wifi_tools_main;
static constexpr OldAppCode wifi_tools_code = built_in<ui_wifi_tools_main>(nullptr, wifi_app_resources);
#endif
constexpr AppDescription wifi_tools_app = old_app(
    "wifi-tools", "WiFi Tools",
    "Network helpers over Wi-Fi: reach and look up hosts on the local network.",
    AppCategory::WiFi, &img_tools, wifi_tools_code);

#if defined(EXCLUDE_BLE_SCANNER)
static constexpr OldAppCode ble_scan_code = LEFT_OUT;
#else
extern app_t ui_ble_scanner_main;
static constexpr OldAppCode ble_scan_code = built_in<ui_ble_scanner_main>(nullptr, bluetooth_app_resources);
#endif
constexpr AppDescription ble_scan_app = old_app(
    "ble-scan", "BLE Scanner",
    "List nearby Bluetooth Low Energy devices the watch can see.",
    AppCategory::Bluetooth, &img_bluetooth, ble_scan_code);

#if defined(EXCLUDE_BLE_HID)
static constexpr OldAppCode ble_hid_code = LEFT_OUT;
#else
extern app_t ui_ble_hid_main;
static constexpr OldAppCode ble_hid_code = built_in<ui_ble_hid_main>(nullptr, bluetooth_app_resources);
#endif
constexpr AppDescription ble_hid_app = old_app(
    "ble-hid", "BLE HID",
    "Use the watch as a Bluetooth keyboard or mouse for another device.",
    AppCategory::Bluetooth, &img_bluetooth, ble_hid_code);

#if defined(EXCLUDE_NFC)
static constexpr OldAppCode nfc_code = LEFT_OUT;
#else
extern app_t ui_nfc_main;
static constexpr OldAppCode nfc_code = built_in<ui_nfc_main>(nullptr, nfc_app_resources);
#endif
constexpr AppDescription nfc_app = old_app(
    "nfc", "NFC",
    "Read NFC tags and save their contents as files.",
    AppCategory::NFC, &img_nfc, nfc_code);

#if !defined(ARDUINO) || !defined(ARDUINO_TWATCH_BASE) || defined(EXCLUDE_PN532)
static constexpr OldAppCode pn532_code = LEFT_OUT;
#else
extern app_t ui_pn532_main;
static constexpr OldAppCode pn532_code = built_in<ui_pn532_main>(board_has_nfc_reader);
#endif
constexpr AppDescription pn532_app = old_app(
    "pn532", "PN532",
    "Low-level NFC access through an attached PN532 reader.",
    AppCategory::NFC, &img_nfc, pn532_code);

#if defined(EXCLUDE_NFC_EMULATION)
static constexpr OldAppCode nfc_card_code = LEFT_OUT;
#else
extern app_t ui_nfc_emulation_main;
static constexpr OldAppCode nfc_card_code = built_in<ui_nfc_emulation_main>(nullptr, nfc_app_resources);
#endif
constexpr AppDescription nfc_card_app = old_app(
    "nfc-card", "NFC Card",
    "Store scanned NFC cards and present a saved UID in listen mode.",
    AppCategory::NFC, &img_nfc, nfc_card_code);
