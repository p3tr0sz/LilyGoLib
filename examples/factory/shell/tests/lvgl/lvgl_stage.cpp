#if defined(LVGL_HOST_TEST)
#include "lvgl_stage.h"

#include "ui_kit/key_holder.h"

static lv_obj_t *full_size(lv_obj_t *parent)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_set_size(box, LV_PCT(100), LV_PCT(100));
    return box;
}

LvglStage::LvglStage()
    : screen(ScriptedScreen::get()), tile(full_size(lv_screen_active())), launcher_group(lv_group_create())
{
    lv_group_set_default(launcher_group);
    launcher_icon = lv_button_create(lv_screen_active());
    lv_obj_move_to_index(launcher_icon, 0);
    lv_obj_set_size(launcher_icon, LV_PCT(100), LV_PCT(100));
    lv_obj_add_event_cb(launcher_icon, [](lv_event_t *event) {
        ++*static_cast<int *>(lv_event_get_user_data(event));
    }, LV_EVENT_CLICKED, &icon_taps);
    lv_obj_remove_flag(tile, LV_OBJ_FLAG_CLICKABLE);        /* a tap beside every app reaches the icon */
    screen.run(50);
}

LvglStage::~LvglStage()
{
    screen.finger.down = screen.encoder.down = screen.keyboard.down = false;
    screen.run(100);
    lv_obj_delete(tile);
    lv_obj_delete(launcher_icon);
    ui_set_default_group(screen.group);         /* as the next test expects the encoder, not without a group */
    lv_group_set_default(nullptr);
    lv_group_delete(launcher_group);
}

bool LvglStage::run_soon(void (*job)(void *), void *user_data)
{
    return lv_async_call(job, user_data) == LV_RESULT_OK;
}

void LvglStage::before_build(const AppDescription &)
{
    s_has_touch = has_touch;
    ui_set_default_group(screen.group);
}

void LvglStage::show_launcher()
{
    ui_set_default_group(launcher_group);
    lv_display_trigger_activity(nullptr);       /* leaving an app counts as activity, as in ui_main.cpp */
}
#endif /* LVGL_HOST_TEST */
