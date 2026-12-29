/**
 * @file  security_apps.cpp
 * @brief Security tools that are not rewritten yet (old_app.h).
 */
#include "old_app.h"

#include "services/board/board.h"

LV_IMG_DECLARE(img_wireless);
LV_IMG_DECLARE(img_scan);
LV_IMG_DECLARE(img_bluetooth);
LV_IMG_DECLARE(img_usb);
LV_IMG_DECLARE(img_wifi);

/* services/: what the app holds while it is open. */
extern const app_resource_t *const wifi_app_resources[];
extern const app_resource_t *const bluetooth_app_resources[];

extern const AppDescription wifi_sniffer_app,
    airspace_app,
    sentinel_app,
    presence_app,
    fido2_key_app,
    evil_portal_app,
    deauth_flood_app,
    beacon_spam_app;

#if defined(EXCLUDE_NUCLEO_TOOLS) || !FACTORY_WEB
static constexpr OldAppCode wifi_sniffer_code = LEFT_OUT;
#else
extern app_t ui_sniffer_main;
static constexpr OldAppCode wifi_sniffer_code = built_in<ui_sniffer_main>(nullptr, wifi_app_resources);
#endif
constexpr AppDescription wifi_sniffer_app = old_app(
    "wifi-sniffer", "WiFi Sniffer",
    "Passively capture 802.11 frames to a PCAP file. Authorized testing only.",
    AppCategory::Security, &img_wireless, wifi_sniffer_code);

#if defined(EXCLUDE_NUCLEO_TOOLS) || !FACTORY_WEB
static constexpr OldAppCode airspace_code = LEFT_OUT;
#else
extern app_t ui_airspace_main;
static constexpr OldAppCode airspace_code = built_in<ui_airspace_main>(nullptr, wifi_app_resources);
#endif
constexpr AppDescription airspace_app = old_app(
    "airspace", "Airspace",
    "Listen for Wi-Fi attacks nearby: deauth and beacon floods, and fake twins of a network.",
    AppCategory::Security, &img_scan, airspace_code);

#if defined(EXCLUDE_NUCLEO_TOOLS) || !FACTORY_WEB
static constexpr OldAppCode sentinel_code = LEFT_OUT;
#else
extern app_t ui_sentinel_main;
static constexpr OldAppCode sentinel_code = built_in<ui_sentinel_main>(nullptr, bluetooth_app_resources);
#endif
constexpr AppDescription sentinel_app = old_app(
    "sentinel", "Sentinel",
    "Listen for Bluetooth trackers nearby and flag those that stay around.",
    AppCategory::Security, &img_bluetooth, sentinel_code);

#if defined(EXCLUDE_NUCLEO_TOOLS) || !FACTORY_WEB
static constexpr OldAppCode presence_code = LEFT_OUT;
#else
extern app_t ui_presence_main;
static constexpr OldAppCode presence_code = built_in<ui_presence_main>(nullptr, wifi_app_resources);
#endif
constexpr AppDescription presence_app = old_app(
    "presence", "Presence",
    "Detect motion in a room from Wi-Fi CSI, and find nearby watches over ESP-NOW.",
    AppCategory::Security, &img_wireless, presence_code);

#if defined(EXCLUDE_NUCLEO_TOOLS) || !FACTORY_WEB
static constexpr OldAppCode fido2_key_code = LEFT_OUT;
#else
extern app_t ui_fido2_main;
static constexpr OldAppCode fido2_key_code = built_in<ui_fido2_main>();
#endif
constexpr AppDescription fido2_key_app = old_app(
    "fido2-key", "FIDO2 Key",
    "Use the watch as a FIDO2 security key. Needs the FIDO firmware.",
    AppCategory::Security, &img_usb, fido2_key_code);

#if defined(EXCLUDE_NUCLEO_TOOLS) || !FACTORY_WEB
static constexpr OldAppCode evil_portal_code = LEFT_OUT;
#else
extern app_t ui_evilportal_main;
static constexpr OldAppCode evil_portal_code = built_in<ui_evilportal_main>(nullptr, wifi_app_resources);
#endif
constexpr AppDescription evil_portal_app = old_app(
    "evil-portal", "Evil Portal",
    "A captive-portal lab for authorized Wi-Fi testing. Use only on networks you own.",
    AppCategory::Security, &img_wifi, evil_portal_code);

#if defined(EXCLUDE_NUCLEO_TOOLS) || !FACTORY_WEB
static constexpr OldAppCode deauth_flood_code = LEFT_OUT;
#else
extern app_t ui_deauthflood_main;
static constexpr OldAppCode deauth_flood_code = built_in<ui_deauthflood_main>(nullptr, wifi_app_resources);
#endif
constexpr AppDescription deauth_flood_app = old_app(
    "deauth-flood", "Deauth Flood",
    "A Wi-Fi deauth test tool for authorized lab use on networks you control.",
    AppCategory::Security, &img_wireless, deauth_flood_code);

#if defined(EXCLUDE_NUCLEO_TOOLS) || !FACTORY_WEB
static constexpr OldAppCode beacon_spam_code = LEFT_OUT;
#else
extern app_t ui_beaconspam_main;
static constexpr OldAppCode beacon_spam_code = built_in<ui_beaconspam_main>(nullptr, wifi_app_resources);
#endif
constexpr AppDescription beacon_spam_app = old_app(
    "beacon-spam", "Beacon Spam",
    "Broadcast test beacon frames for authorized research on equipment you own.",
    AppCategory::Security, &img_wireless, beacon_spam_code);
