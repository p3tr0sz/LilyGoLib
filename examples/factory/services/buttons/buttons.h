/**
 * @file  buttons.h
 * @brief What the buttons of the board report.
 */
#pragma once

#include "core/app/app_instance.h"

/* Called for each press, once it is known to be over or long. By one thread, which need not be that of the UI. */
typedef void (*ButtonListener)(AppButton button, ButtonPress press);

/* Once, at the start. The power chip reports Power; every other button of the board is Boot, also where a board has several
 * or another one than BOOT. Power has no double click. */
void listen_to_buttons(ButtonListener listener);

#ifndef ARDUINO
/* As if a person had pressed it. */
void sim_report_button(AppButton button, ButtonPress press);
#endif
