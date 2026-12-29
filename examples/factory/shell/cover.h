/**
 * @file  cover.h
 * @brief Whether something lies over the open app: the ring page, the power menu, the low battery page, a message.
 */
#pragma once

/* A widget of the top layer that fills the display and takes every touch. A toast does neither. What is new counts at once,
 * not from the next frame. UI thread, outside of LVGL's own calls. */
bool is_app_covered();
