/**
 * @file  create_screen.h
 * @brief The one screen of the app, without LVGL's types, for its description.
 */
#pragma once

#include "core/app/app_instance.h"
#include "services/steps/steps.h"

namespace steps {

AppInstance create_screen(StepCounter &counter);

}   // namespace steps
