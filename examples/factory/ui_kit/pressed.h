/**
 * @file  pressed.h
 * @brief Whether a person is touching or pressing something right now, and the end of that.
 */
#pragma once

/* A finger is on the screen, or a key is held. A list drawn again now would take the row away under it, and the tap
 * would be lost. */
bool ui_is_something_pressed();

/* A finger still down does nothing more until it is lifted, as when LVGL deletes the widget below it. */
void ui_let_go_of_fingers();
