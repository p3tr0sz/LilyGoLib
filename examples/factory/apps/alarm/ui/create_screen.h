/**
 * @file  create_screen.h
 * @brief The first page of the app, without LVGL's types, for its description.
 */
#pragma once

#include "apps/alarm/application/alarm_editing.h"
#include "core/app/app_instance.h"

namespace alarms {

AppInstance create_screen(const AlarmEditing &editing);

}   // namespace alarms
