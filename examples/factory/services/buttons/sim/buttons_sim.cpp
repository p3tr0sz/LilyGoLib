/**
 * @file  buttons_sim.cpp
 * @brief The simulator has no buttons: a test hook presses them (web_tool_display_dev.cpp).
 */
#ifndef ARDUINO

#include "../buttons.h"

static ButtonListener s_listener = nullptr;

void listen_to_buttons(ButtonListener listener)
{
    s_listener = listener;
}

void sim_report_button(AppButton button, ButtonPress press)
{
    if (s_listener) s_listener(button, press);
}

#endif
