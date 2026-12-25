/**
 * @file  storage_apps.cpp
 * @brief SD card and USB apps that are not rewritten yet (old_app.h).
 */
#include "old_app.h"

#include "services/board/board.h"

LV_IMG_DECLARE(img_sdcard);
LV_IMG_DECLARE(img_file_manager);
LV_IMG_DECLARE(img_usb);

extern const AppDescription sd_card_app,
    files_app,
    usb_disk_app,
    bad_usb_app;

#if defined(EXCLUDE_SD_APPS)
static constexpr OldAppCode sd_card_code = LEFT_OUT;
#else
extern app_t ui_sdcard_main;
static constexpr OldAppCode sd_card_code = built_in<ui_sdcard_main>(board_has_sd_storage);
#endif
constexpr AppDescription sd_card_app = old_app(
    "sd-card", "SD Card",
    "SD card status: capacity, free space and mount state.",
    AppCategory::Tools, &img_sdcard, sd_card_code);

#if defined(EXCLUDE_SD_APPS) || defined(EXCLUDE_SD_MANAGER)
static constexpr OldAppCode files_code = LEFT_OUT;
#else
extern app_t ui_sd_manager_main;
static constexpr OldAppCode files_code = built_in<ui_sd_manager_main>(board_has_sd_storage);
#endif
constexpr AppDescription files_app = old_app(
    "files", "Files",
    "Browse, copy, move, rename and delete files on the SD card and flash.",
    AppCategory::Tools, &img_file_manager, files_code);

#if defined(EXCLUDE_SD_APPS) || defined(EXCLUDE_USB_DISK) || !FACTORY_HAS_USB_DEVICE
static constexpr OldAppCode usb_disk_code = LEFT_OUT;
#else
extern app_t ui_usb_disk_main;
static constexpr OldAppCode usb_disk_code = built_in<ui_usb_disk_main>(board_has_sd_storage);
#endif
constexpr AppDescription usb_disk_app = old_app(
    "usb-disk", "USB Disk",
    "Expose the SD card to a computer as a USB drive.",
    AppCategory::USB, &img_sdcard, usb_disk_code);

#if defined(EXCLUDE_SD_APPS) || defined(EXCLUDE_BAD_USB) || !FACTORY_HAS_USB_DEVICE
static constexpr OldAppCode bad_usb_code = LEFT_OUT;
#else
extern app_t ui_bad_usb_main;
static constexpr OldAppCode bad_usb_code = built_in<ui_bad_usb_main>(board_has_sd_storage);
#endif
constexpr AppDescription bad_usb_app = old_app(
    "bad-usb", "BadUSB",
    "Run a USB keyboard script when plugged into a computer. Authorized testing only.",
    AppCategory::USB, &img_usb, bad_usb_code);
