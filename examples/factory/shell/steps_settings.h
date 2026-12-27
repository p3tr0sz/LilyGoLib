/**
 * @file  steps_settings.h
 * @brief Settings > Steps: the switch of the step counter, and the other places where a person switches it.
 */
#pragma once

#include "services/steps/steps.h"

#include <lvgl.h>

/* On an empty page. `counter` outlives it. */
void build_steps_settings(lv_obj_t *page, StepCounter &counter);

/* For a corner that is chosen for steps. Tells the person when the switch was not saved. */
void switch_steps_on(StepCounter &counter);
