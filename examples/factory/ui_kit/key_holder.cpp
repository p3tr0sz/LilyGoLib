#include "key_holder.h"

#include "made.h"
#include "widget_life.h"

#include <utility>

KeyHolder *KeyHolder::s_top = nullptr;
KeyHolder::Press KeyHolder::s_held;

static bool has_keys(lv_indev_t *input)
{
    const lv_indev_type_t type = lv_indev_get_type(input);
    return type == LV_INDEV_TYPE_ENCODER || type == LV_INDEV_TYPE_KEYPAD;
}

static void give_keys_to(lv_group_t *group)
{
    for (lv_indev_t *input = lv_indev_get_next(nullptr); input; input = lv_indev_get_next(input)) {
        if (has_keys(input)) lv_indev_set_group(input, group);
    }
}

/* A key that is down was meant for what had the keys until now: lifting it must not click what gets them. In a callback of
 * a key LVGL goes on with the group and the widget it had, which may both be gone by then: it only stops when it is told. No
 * widget hears of that, a key has none for LVGL to report to. */
static void stop_keys()
{
    for (lv_indev_t *input = lv_indev_get_next(nullptr); input; input = lv_indev_get_next(input)) {
        if (!has_keys(input)) continue;
        if (lv_indev_get_state(input) == LV_INDEV_STATE_PRESSED) lv_indev_wait_release(input);
        if (input == lv_indev_active()) lv_indev_reset(input, nullptr);
    }
}

KeyHolder::KeyHolder() : group_(ui_made(lv_group_create())), below_(s_top)
{
    s_top = this;
    note_held_press();
    stop_keys();
    give_keys_to(group_);
}

KeyHolder::~KeyHolder()
{
    KeyHolder **link = &s_top;
    while (*link != this) link = &(*link)->below_;
    *link = below_;
    stop_keys();
    give_keys_to(group_with_keys());
    lv_group_delete(group_);
}

void KeyHolder::note_held_press()
{
    for (lv_indev_t *input = lv_indev_get_next(nullptr); input; input = lv_indev_get_next(input)) {
        lv_group_t *const group = has_keys(input) ? lv_indev_get_group(input) : nullptr;
        lv_obj_t *const focused = group ? lv_group_get_focused(group) : nullptr;
        if (!focused || lv_indev_get_state(input) != LV_INDEV_STATE_PRESSED) continue;
        if (lv_obj_has_state(focused, LV_STATE_PRESSED)) s_held = { focused, input };
    }
}

void KeyHolder::end_held_press()
{
    const Press held = std::exchange(s_held, Press{});
    if (held.widget && ui_exists(held.widget)) lv_obj_send_event(held.widget, LV_EVENT_INDEV_RESET, held.input);
}

bool ui_are_there_keys()
{
    for (lv_indev_t *input = lv_indev_get_next(nullptr); input; input = lv_indev_get_next(input)) {
        if (has_keys(input) && lv_indev_get_group(input)) return true;
    }
    return false;
}

void ui_set_default_group(lv_group_t *group)
{
    lv_group_set_default(group);
    give_keys_to(KeyHolder::group_with_keys());
}
