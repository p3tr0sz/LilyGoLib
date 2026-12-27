/**
 * @file  usb_disk_overlay.h
 * @brief What USB Disk shows while a computer has the storage of the watch.
 */
#pragma once

#include <lvgl.h>

/* Over the whole screen until the caller deletes it. The app switches every input off meanwhile, so no touch could light
 * the display again: it stays lit. storage: its name, "SD Card". */
lv_obj_t *create_usb_disk_overlay(const char *storage);
