/**
 * @file  feedback_wiring.h
 * @brief Gives the shared widgets the vibration motor (ui_kit/feedback.h), the same way for the watch and the
 *        simulator. Call it before the first widget is made.
 */
#pragma once

void ui_feedback_connect(void);
