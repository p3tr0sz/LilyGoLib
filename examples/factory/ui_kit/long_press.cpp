#include "long_press.h"

static constexpr uint16_t USUAL_LONG_PRESS_MS = 400;        /* LV_INDEV_DEF_LONG_PRESS_TIME, private to lv_indev.c */
static constexpr uint16_t NEVER = 0xFFFF;

void ui_hold_off_long_press(lv_indev_t *finger) { lv_indev_set_long_press_time(finger, NEVER); }
void ui_allow_long_press(lv_indev_t *finger) { lv_indev_set_long_press_time(finger, USUAL_LONG_PRESS_MS); }
