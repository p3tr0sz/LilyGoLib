/**
 * @file  toast.h
 * @brief A short message at the bottom of the screen that goes away by itself.
 */
#pragma once

/* It lies over everything and does not belong to the app: it stays when the app closes. A new one replaces it. Without
 * the little memory it takes there is none. */
void ui_toast(const char *text);
