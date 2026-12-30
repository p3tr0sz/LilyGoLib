/**
 * @file  toast.h
 * @brief A short message at the bottom of the screen that goes away by itself.
 */
#pragma once

#include <cstdint>

constexpr uint32_t UI_TOAST_MS = 1400;

/* It lies over everything and does not belong to the app: it stays when the app closes. A new one replaces it. Without
 * the little memory it takes there is none. */
void ui_toast(const char *text);        /* for UI_TOAST_MS, which is enough for a few words */
void ui_toast(const char *text, uint32_t shown_ms);
