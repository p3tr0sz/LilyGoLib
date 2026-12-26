/**
 * @file  pressed.h
 * @brief Whether a person is touching or pressing something right now.
 */
#pragma once

/* A finger is on the screen, or a key is held. A list drawn again now would take the row away under it, and the tap
 * would be lost. */
bool ui_is_something_pressed();
