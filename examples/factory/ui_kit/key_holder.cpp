#include "key_holder.h"

#include "made.h"

KeyHolder *KeyHolder::s_top = nullptr;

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

/* A key that is down was meant for what had the keys until now: lifting it must not click what gets them. */
static void ignore_keys_that_are_down()
{
    for (lv_indev_t *input = lv_indev_get_next(nullptr); input; input = lv_indev_get_next(input)) {
        if (has_keys(input) && lv_indev_get_state(input) == LV_INDEV_STATE_PRESSED) lv_indev_wait_release(input);
    }
}

KeyHolder::KeyHolder() : group_(ui_made(lv_group_create())), below_(s_top)
{
    s_top = this;
    ignore_keys_that_are_down();
    give_keys_to(group_);
}

KeyHolder::~KeyHolder()
{
    KeyHolder **link = &s_top;
    while (*link != this) link = &(*link)->below_;
    *link = below_;
    ignore_keys_that_are_down();
    give_keys_to(group_with_keys());
    /* In a callback of a key LVGL still works with the group. It only stops when it is told. */
    lv_indev_t *const input = lv_indev_active();
    if (input && has_keys(input)) lv_indev_reset(input, nullptr);
    lv_group_delete(group_);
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
