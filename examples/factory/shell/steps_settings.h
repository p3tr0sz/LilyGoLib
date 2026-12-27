/**
 * @file  steps_settings.h
 * @brief Settings > Steps: the switch of the step counter.
 */
#pragma once

#include "services/steps/steps.h"

#include <lvgl.h>

/* On an empty page. `counter` outlives it. */
void build_steps_settings(lv_obj_t *page, StepCounter &counter);
