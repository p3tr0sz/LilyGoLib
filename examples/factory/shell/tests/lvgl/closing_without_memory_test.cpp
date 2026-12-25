#if defined(LVGL_HOST_TEST)
/**
 * @file  closing_without_memory_test.cpp
 * @brief An app that goes while LVGL has no memory left: until the app has given back what it had, closing
 *        asks for none, and what is touched elsewhere is not disturbed.
 */
#include "nosy_app.h"
#include "ui_kit/tests/lvgl/lvgl_memory.h"

#include <new>
#include <optional>

static std::optional<LvglShortage> s_shortage;
static int s_refused;

/* With the look of the theme, whose scrollbar changes while it scrolls. */
static lv_obj_t *add_list(lv_obj_t *parent)
{
    lv_obj_t *list = lv_obj_create(parent);
    lv_obj_set_pos(list, 0, 200);
    lv_obj_set_size(list, 300, 300);
    lv_obj_set_size(lv_obj_create(list), 200, 3000);
    lv_obj_update_layout(list);
    return list;
}

static void scroll(ScriptedScreen &screen, uint32_t ms)
{
    screen.run(50);
    screen.press(screen.finger, 60, 450);
    screen.slide(screen.finger, 0, -200, ms);
}

/* The list goes on by itself. */
static void flick(ScriptedScreen &screen)
{
    scroll(screen, 60);
    screen.finger.down = false;
    screen.run(20);
}

/* The app gives the memory back, first thing in its destructor. */
static void end_shortage()
{
    s_refused = s_shortage->refused();
    s_shortage.reset();
}

/* The launcher, on which an app is to open and cannot. */
class FailedOpening {
public:
    FailedOpening()
    {
        app.create = create_nosy;
        s_heard = Heard();
        s_script = NosyScript();
        s_script.on_build = [] {
            lv_group_focus_obj(s_app->field);
            s_shortage.emplace();
            throw std::bad_alloc();
        };
        s_script.on_end = end_shortage;
    }

    void open()
    {
        host.open(app);
        EXPECT_EQ(s_refused, 0);
        EXPECT_EQ(stage.stopped, 1);
        EXPECT_EQ(s_heard.destroyed, 1);
        EXPECT_EQ(s_heard.after_the_end.size(), 0u);
        EXPECT_EQ(lv_obj_get_child_count(stage.tile), 0u);
    }

    LvglStage stage;
    ScriptedScreen &screen = stage.screen;
    AppHost host{ stage };
    AppDescription app = fixture_app("greedy");
};

TEST(failed_opening_without_memory_leaves_a_finger_on_the_launcher_alone)
{
    FailedOpening failed;
    failed.screen.press(failed.screen.finger, 60, 60);
    EXPECT_TRUE(lv_obj_has_state(failed.stage.launcher_icon, LV_STATE_PRESSED));
    failed.open();
    EXPECT_TRUE(lv_obj_has_state(failed.stage.launcher_icon, LV_STATE_PRESSED));
    failed.screen.lift(failed.screen.finger);
    EXPECT_EQ(failed.stage.icon_taps, 1);
}

TEST(failed_opening_without_memory_leaves_a_list_that_still_rolls_alone)
{
    FailedOpening failed;
    ScriptedScreen &screen = failed.screen;
    lv_obj_t *list = add_list(failed.stage.launcher);
    flick(screen);
    EXPECT_TRUE(lv_indev_get_scroll_obj(screen.finger.device) == list);
    const int32_t rolled = lv_obj_get_scroll_y(list);
    failed.open();
    EXPECT_TRUE(lv_indev_get_scroll_obj(screen.finger.device) == list);
    screen.run(100);
    EXPECT_TRUE(lv_obj_get_scroll_y(list) > rolled);
}

/* The last memory goes while the app is open and something is going on, and then it is closed. */
static void close_without_memory(OpenApp &open)
{
    s_script.on_end = end_shortage;
    s_shortage.emplace();
    open.host.close_old_app();
    EXPECT_EQ(s_refused, 0);
    open.stage.screen.lift(open.stage.screen.finger);
    open.stage.screen.lift(open.stage.screen.encoder);
    open.expect_closed();
}

TEST(closing_without_memory_with_a_finger_on_a_button)
{
    OpenApp open;
    open.stage.screen.press(open.stage.screen.finger, 60, 60);
    EXPECT_TRUE(lv_obj_has_state(s_app->button, LV_STATE_PRESSED));
    close_without_memory(open);
    EXPECT_TRUE(s_heard.while_alive(LV_EVENT_INDEV_RESET) > 0);
}

TEST(closing_without_memory_with_a_finger_on_the_open_list_of_a_dropdown)
{
    OpenApp open;
    s_app->open_a_dropdown();
    open.stage.screen.run(50);
    lv_area_t list;
    lv_obj_get_coords(s_app->dropdown_list, &list);
    open.stage.screen.press(open.stage.screen.finger, list.x1 + 20, list.y1 + 20);
    EXPECT_TRUE(lv_obj_has_state(s_app->dropdown_list, LV_STATE_PRESSED));
    close_without_memory(open);
}

TEST(closing_without_memory_while_a_finger_scrolls)
{
    OpenApp open;
    lv_obj_t *list = add_list(s_app->root);
    scroll(open.stage.screen, 200);
    EXPECT_TRUE(lv_indev_get_scroll_obj(open.stage.screen.finger.device) == list);
    close_without_memory(open);
}

TEST(closing_without_memory_while_a_list_still_rolls_after_a_flick)
{
    OpenApp open;
    lv_obj_t *list = add_list(s_app->root);
    flick(open.stage.screen);
    EXPECT_TRUE(lv_indev_get_scroll_obj(open.stage.screen.finger.device) == list);
    close_without_memory(open);
}

TEST(closing_without_memory_while_a_list_scrolls_by_itself)
{
    OpenApp open;
    lv_obj_scroll_to_y(add_list(s_app->root), 800, LV_ANIM_ON);
    open.stage.screen.run(50);
    close_without_memory(open);
}

TEST(closing_without_memory_on_the_whole_screen)
{
    OpenApp open(NosyScript(), AppFrame::WholeScreen);
    lv_group_focus_obj(s_app->field);
    open.stage.screen.run(200);
    open.stage.screen.press(open.stage.screen.finger, 60, 60);
    close_without_memory(open);
}

TEST(closing_without_memory_with_a_focused_field_being_edited)
{
    OpenApp open;
    lv_group_focus_obj(s_app->field);
    lv_group_set_editing(open.stage.screen.group, true);
    open.stage.screen.run(200);
    close_without_memory(open);
    EXPECT_TRUE(s_heard.while_alive(LV_EVENT_DEFOCUSED) > 0);
}

TEST(closing_without_memory_while_the_encoder_is_held_down)
{
    OpenApp open;
    lv_group_focus_obj(s_app->button);
    open.stage.screen.press(open.stage.screen.encoder);
    close_without_memory(open);
}
#endif /* LVGL_HOST_TEST */
