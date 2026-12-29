/**
 * @file  change_toast.h
 * @brief What a person is told after a change of an alarm.
 */
#pragma once

#include "apps/alarm/application/alarm_editing.h"

namespace alarms {

/* That it was not saved, or when it rings, or `otherwise`, or nothing. Below it always when a snooze has ended: nobody may
 * lose one unnoticed, and a toast of its own would hide this one. */
void say(const Change &change, const char *otherwise = "");

}   // namespace alarms
