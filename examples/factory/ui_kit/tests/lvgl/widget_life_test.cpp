#if defined(LVGL_HOST_TEST)
/**
 * @file  widget_life_test.cpp
 * @brief Pointers to widgets that are there, gone, or going. The address checker of the host tests ends a test that
 *        reads a deleted widget.
 */
#include "scripted_screen.h"
#include "tools/host_test.h"
#include "ui_kit/widget_life.h"

#include <string.h>

static lv_obj_t *make_widget(lv_obj_t *parent = nullptr)
{
    ScriptedScreen::get();
    return lv_label_create(lv_obj_create(parent ? parent : lv_screen_active()));
}

static void expect_exists_until_deleted(lv_obj_t *widget)
{
    EXPECT_TRUE(ui_exists(widget));
    EXPECT_TRUE(ui_exists(lv_obj_get_parent(widget)));
    lv_obj_delete(lv_obj_get_parent(widget));
    EXPECT_FALSE(ui_exists(widget));
}

TEST(widget_on_the_screen_exists_until_it_is_deleted) { expect_exists_until_deleted(make_widget()); }

TEST(widget_on_the_top_layer_exists_until_it_is_deleted)
{
    ScriptedScreen::get();
    expect_exists_until_deleted(make_widget(lv_layer_top()));
}

TEST(widget_on_a_screen_that_is_not_shown_exists_until_it_is_deleted)
{
    ScriptedScreen::get();
    lv_obj_t *screen = lv_obj_create(nullptr);
    EXPECT_TRUE(ui_exists(screen));
    expect_exists_until_deleted(make_widget(screen));
    lv_obj_delete(screen);
    EXPECT_FALSE(ui_exists(screen));
}

TEST(no_widget_does_not_exist)
{
    ScriptedScreen::get();
    EXPECT_FALSE(ui_exists(nullptr));
}

/* What the widget left in its memory may still be in it, with the way from there up to a screen. */
TEST(memory_of_a_deleted_widget_that_now_is_something_else_is_no_widget)
{
    lv_obj_t *widget = make_widget();
    alignas(void *) unsigned char memory[64];
    memcpy(memory, widget, sizeof(memory));
    lv_obj_t *something_else = reinterpret_cast<lv_obj_t *>(memory);
    EXPECT_TRUE(lv_obj_get_parent(something_else) == lv_obj_get_parent(widget));
    EXPECT_FALSE(ui_exists(something_else));
    lv_obj_delete(lv_obj_get_parent(widget));
}

TEST(widget_is_being_deleted_with_what_is_around_it)
{
    static lv_obj_t *s_beside_it;
    static int s_checked;
    s_checked = 0;
    s_beside_it = make_widget();
    lv_obj_t *widget = make_widget();
    EXPECT_FALSE(ui_is_being_deleted(widget));
    lv_obj_add_event_cb(lv_obj_get_parent(widget), [](lv_event_t *event) {
        s_checked++;
        EXPECT_TRUE(ui_is_being_deleted(static_cast<lv_obj_t *>(lv_event_get_user_data(event))));
        EXPECT_FALSE(ui_is_being_deleted(s_beside_it));
    }, LV_EVENT_DELETE, widget);
    lv_obj_delete(lv_obj_get_parent(widget));
    EXPECT_EQ(s_checked, 1);
    lv_obj_delete(lv_obj_get_parent(s_beside_it));
}

TEST(widget_with_nothing_on_it_being_deleted_goes_at_once)
{
    lv_obj_t *widget = make_widget(), *around = lv_obj_get_parent(widget);
    ui_delete_when_possible(around);
    EXPECT_FALSE(ui_exists(around));
}

/* lv_obj_delete() would not come back from there. */
TEST(widget_around_one_being_deleted_is_hidden_at_once_and_goes_soon)
{
    static lv_obj_t *s_around;
    lv_obj_t *widget = make_widget();
    s_around = lv_obj_get_parent(widget);
    lv_obj_add_event_cb(widget, [](lv_event_t *) { ui_delete_when_possible(s_around); }, LV_EVENT_DELETE, nullptr);
    lv_obj_delete(widget);
    EXPECT_FALSE(ui_exists(widget));
    EXPECT_TRUE(ui_exists(s_around) && lv_obj_has_flag(s_around, LV_OBJ_FLAG_HIDDEN));
    ScriptedScreen::get().run(50);
    EXPECT_FALSE(ui_exists(s_around));
}
#endif /* LVGL_HOST_TEST */
