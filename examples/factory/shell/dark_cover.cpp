#include "dark_cover.h"

#include "ui_kit/made.h"
#include "ui_kit/pressed.h"

DarkCover::DarkCover() : area_(ui_made(lv_obj_create(lv_layer_sys())))
{
    lv_obj_remove_style_all(area_);         /* it draws nothing, also while the backlight comes on */
    lv_obj_set_size(area_, LV_PCT(100), LV_PCT(100));
    lv_obj_remove_flag(area_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(area_, LV_OBJ_FLAG_HIDDEN);
}

DarkCover::~DarkCover()
{
    lv_obj_delete(area_);
}

void DarkCover::show()
{
    lv_obj_remove_flag(area_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_update_layout(area_);            /* it lies over everything from now on, not from the next frame */
    ui_let_go_of_fingers();
    if (!ui_are_there_keys()) return;
    try {
        keys_.emplace();
    } catch (const std::bad_alloc &) {      /* then a key may do something, but the display goes dark */
        return;
    }
    KeyHolder::end_held_press();
}

/* A finger that is down stays with the area until it is lifted, also when that is hidden. */
void DarkCover::hide()
{
    keys_.reset();
    lv_obj_add_flag(area_, LV_OBJ_FLAG_HIDDEN);
}
