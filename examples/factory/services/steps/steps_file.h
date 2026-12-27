/**
 * @file  steps_file.h
 * @brief The text of steps.json. Firmware before December 2026 wrote another one there, with a day that was always the same
 *        and the steps of many days: it has none of these names, so it reads as nothing.
 */
#pragma once

#include "step_days.h"

#include <string>

std::string steps_file_text(const KeptDays &days);
KeptDays days_in_steps_file(const std::string &text);       /* nothing of a file that is damaged */
