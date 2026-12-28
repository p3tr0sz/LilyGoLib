/**
 * @file  steps_file.h
 * @brief The text of steps.json: {"today":20449,"steps":5000,"before":[[20448,700],[20447,0]]}, each day with its steps.
 *
 * Two older forms are read or refused:
 * - With one day before today, as "other_day" and "other_steps": both days are taken. That firmware refuses a file with any
 *   other name in it, so "before" cannot stand beside its own: after going back to it, it counts today from 0. It puts no
 *   step on a wrong day.
 * - Firmware before December 2026 wrote a day that nobody had set (the driver of the RTC leaves tm_yday as it is), so its
 *   steps could be of many days. It has none of these names and reads as nothing.
 */
#pragma once

#include "kept_days.h"

#include <string>

std::string steps_file_text(const KeptDays &days);
KeptDays days_in_steps_file(const std::string &text);       /* nothing of a file that is damaged */
