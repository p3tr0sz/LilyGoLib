#include "screen_size.h"

#include <lvgl.h>

bool ui_is_small_screen()
{
    return lv_display_get_horizontal_resolution(nullptr) <= 240 || lv_display_get_vertical_resolution(nullptr) <= 240;
}
