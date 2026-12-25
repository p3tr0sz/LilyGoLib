#if defined(LVGL_HOST_TEST)
/**
 * @file  lifted_widget_test.cpp
 * @brief What keyboard_test.cpp cannot reach: the keyboard does not even try to lift such a widget.
 */
#include "scripted_screen.h"
#include "tools/host_test.h"
#include "ui_kit/lifted_widget.h"

TEST(widget_stays_with_its_parent_when_that_is_being_deleted)
{
    ScriptedScreen::get();
    const uint32_t others = lv_obj_get_child_count(lv_layer_top());
    lv_obj_t *parent = lv_obj_create(lv_screen_active());
    lv_obj_add_event_cb(parent, [](lv_event_t *event) {
        ui_lift(static_cast<lv_obj_t *>(lv_event_get_user_data(event)));
    }, LV_EVENT_DELETE, lv_obj_create(parent));
    lv_obj_delete(parent);
    EXPECT_EQ(lv_obj_get_child_count(lv_layer_top()), others);
}
#endif /* LVGL_HOST_TEST */
