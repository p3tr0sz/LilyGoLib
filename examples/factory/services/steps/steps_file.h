/**
 * @file  steps_file.h
 * @brief The text of steps.json. Firmware before December 2026 wrote another one there, with a day that nobody had set
 *        (the driver of the RTC leaves tm_yday as it is), so its steps could be of many days: it has none of these names and
 *        reads as nothing.
 */
#pragma once

#include "step_days.h"

#include <string>

std::string steps_file_text(const KeptDays &days);
KeptDays days_in_steps_file(const std::string &text);       /* nothing of a file that is damaged */
