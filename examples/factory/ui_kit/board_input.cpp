#include "board_input.h"

#include "keyboard.h"

static BoardInput s_input = { true, [] { return false; }, [] {}, [] {}, nullptr };

void ui_set_board_input(const BoardInput &input) { s_input = input; }
const BoardInput &ui_board_input() { return s_input; }

void enable_keyboard() { s_input.turn_keys_on(); }
void disable_keyboard() { s_input.turn_keys_off(); }
bool ui_soft_keyboard_should_open(void) { return s_input.has_touch && !s_input.has_keys(); }

lv_indev_type_t ui_device_behind(lv_event_t *event)
{
    lv_indev_t *device = lv_event_get_indev(event);
    if (!device) device = lv_indev_active();
    return device ? lv_indev_get_type(device) : LV_INDEV_TYPE_NONE;
}
