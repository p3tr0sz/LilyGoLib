#if defined(LVGL_HOST_TEST)
#include "lvgl_stage.h"

#include "ui_kit/page.h"

lv_obj_t *s_back_button = nullptr;
static bool s_has_touch = true;

static lv_obj_t *full_size(lv_obj_t *parent)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_set_size(box, LV_PCT(100), LV_PCT(100));
    return box;
}

lv_obj_t *ui_create_app_page(lv_obj_t *parent, const char *title, lv_event_cb_t back_cb)
{
    lv_obj_t *page = full_size(parent);
    lv_obj_t *bar = lv_obj_create(page);
    lv_obj_t *back = lv_button_create(bar);
    lv_obj_add_event_cb(back, back_cb, LV_EVENT_CLICKED, nullptr);
    lv_label_set_text(lv_label_create(bar), title);
    lv_obj_t *content = full_size(page);
    lv_obj_set_user_data(content, page);
    ui_enable_page_back(page, back);
    return content;
}

void ui_enable_page_back(lv_obj_t *, lv_obj_t *back)
{
    s_back_button = back;
    if (s_has_touch) lv_obj_add_flag(back, LV_OBJ_FLAG_HIDDEN);
}

void ui_destroy_app_page(lv_obj_t *content)
{
    if (lv_group_t *group = lv_group_get_default()) {
        lv_group_remove_all_objs(group);
        lv_group_set_editing(group, false);
    }
    lv_obj_delete(static_cast<lv_obj_t *>(lv_obj_get_user_data(content)));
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
    lv_group_set_default(nullptr);
    lv_indev_set_group(screen.encoder.device, screen.group);    /* as the next test expects it, not without one */
    lv_group_delete(launcher_group);
}

bool LvglStage::run_soon(void (*job)(void *), void *user_data)
{
    return lv_async_call(job, user_data) == LV_RESULT_OK;
}

void LvglStage::before_build(const AppDescription &)
{
    s_has_touch = has_touch;
    lv_group_set_default(screen.group);
    lv_indev_set_group(screen.encoder.device, screen.group);
}

void LvglStage::show_launcher()
{
    lv_group_set_default(launcher_group);
    lv_indev_set_group(screen.encoder.device, launcher_group);
}
#endif /* LVGL_HOST_TEST */
