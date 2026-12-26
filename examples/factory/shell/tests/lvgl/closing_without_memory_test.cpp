#if defined(LVGL_HOST_TEST)
/**
 * @file  closing_without_memory_test.cpp
 * @brief The reserve is enough for LVGL to close an app when its memory is used up. OpenApp::close() closes every app
 *        of these tests that way; here are the other ways out, and what takes the most.
 */
#include "nosy_app.h"

#include <new>

static void press_page_back() { lv_obj_send_event(s_back_button, LV_EVENT_CLICKED, nullptr); }

TEST(closing_without_memory_by_the_back_button)
{
    OpenApp open;
    lv_group_focus_obj(s_app->field);
    open.close_by(press_page_back);
}

TEST(closing_without_memory_at_once)
{
    OpenApp open;
    lv_group_focus_obj(s_app->field);
    open.close_by([&] { open.host.close_old_app(); });
}

TEST(closing_without_memory_while_a_finger_swipes_back)
{
    OpenApp open;
    ScriptedScreen &screen = open.stage.screen;
    screen.press(screen.finger, 10, 250);
    screen.slide(screen.finger, 150, 0, 100);
    open.close_by([&] { open.host.close_old_app(); });
}

/* The content does not scroll, so what is around it does. */
TEST(closing_without_memory_while_a_finger_scrolls_what_is_around_the_page)
{
    OpenApp open;
    ScriptedScreen &screen = open.stage.screen;
    lv_obj_t *around = lv_obj_get_parent(s_app->root);
    lv_obj_remove_flag(s_app->root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_height(s_app->root, 2000);
    screen.run(50);
    screen.press(screen.finger, 60, 250);
    screen.slide(screen.finger, 0, -150, 200);
    EXPECT_TRUE(lv_indev_get_scroll_obj(screen.finger.device) == around);
    open.close_by([&] { open.host.close_old_app(); });
}

/* Looks different while it is touched, scrolled or focused, and gets there in steps. */
class MovingLook {
public:
    MovingLook()
    {
        static constexpr lv_style_prop_t CHANGED[] = { LV_STYLE_TEXT_LETTER_SPACE, LV_STYLE_BORDER_WIDTH,
            LV_STYLE_OUTLINE_WIDTH, LV_STYLE_SHADOW_WIDTH, LV_STYLE_TRANSLATE_X, LV_STYLE_TRANSLATE_Y,
            LV_STYLE_TRANSFORM_WIDTH, LV_STYLE_TRANSFORM_HEIGHT, LV_STYLE_PROP_INV };
        lv_style_transition_dsc_init(&steps_, CHANGED, lv_anim_path_linear, 400, 0, nullptr);
        for (lv_style_t *style : { &at_rest_, &in_use_ }) {
            lv_style_init(style);
            lv_style_set_transition(style, &steps_);
        }
        lv_style_value_t wider = {};
        wider.num = 5;
        for (const lv_style_prop_t *prop = CHANGED; *prop != LV_STYLE_PROP_INV; prop++) {
            lv_style_set_prop(&in_use_, *prop, wider);
        }
    }
    ~MovingLook()
    {
        lv_style_reset(&at_rest_);
        lv_style_reset(&in_use_);
    }

    void dress(lv_obj_t *widget)
    {
        lv_obj_add_style(widget, &at_rest_, 0);
        for (lv_state_t state : { LV_STATE_PRESSED, LV_STATE_SCROLLED, LV_STATE_FOCUSED }) {
            lv_obj_add_style(widget, &in_use_, state);
        }
    }

private:
    lv_style_t at_rest_, in_use_;
    lv_style_transition_dsc_t steps_;
};

/* The most found so far: the list goes back to its look at rest, and every row in it has to follow. */
TEST(closing_without_memory_while_a_list_of_200_rows_scrolls)
{
    MovingLook look;
    OpenApp open;
    ScriptedScreen &screen = open.stage.screen;
    lv_obj_t *list = lv_list_create(s_app->root);
    lv_obj_set_pos(list, 0, 200);
    lv_obj_set_size(list, 300, 300);
    look.dress(list);
    for (int row = 0; row < 200; row++) look.dress(lv_list_add_button(list, nullptr, "row"));
    screen.run(50);
    screen.press(screen.finger, 60, 450);
    screen.slide(screen.finger, 0, -200, 200);
    screen.run(500);
    EXPECT_TRUE(lv_indev_get_scroll_obj(screen.finger.device) == list);
    open.close_by([&] { open.host.close_old_app(); });
    EXPECT_TRUE(open.lvgl_held > 8 * 1024);     /* or this is no longer the case it is meant to be */
}

/* LVGL's memory goes while the app is built, and the app gives up. */
TEST(failed_build_without_memory_goes_back_to_the_launcher)
{
    LvglStage stage;
    FakeHeap heap;
    AppHost host{ stage, heap, NO_APPS };
    AppDescription app = fixture_app("greedy");
    app.create = create_nosy;
    s_heard = Heard();
    std::unique_ptr<ClosingWithoutMemory> shortage;
    s_script = NosyScript();
    s_script.on_build = [&] {
        lv_group_focus_obj(s_app->field);
        shortage = std::make_unique<ClosingWithoutMemory>(heap);
        throw std::bad_alloc();
    };
    EXPECT_TRUE(host.open(app));
    shortage->expect_enough();
    shortage.reset();
    EXPECT_EQ(stage.stopped, 1);
    EXPECT_EQ(s_heard.destroyed, 1);
    EXPECT_EQ(lv_obj_get_child_count(stage.tile), 0u);
    s_script = NosyScript();
}

/* It is turned away before anything of it is on the screen, whatever memory it lacks. */
static void expect_refused_without_lvgl(const std::function<void(FakeHeap &, AppDescription &)> &spoil)
{
    static constexpr AppBuffer PICTURE = { "picture", 1024, MemoryKind::Large };
    LvglStage stage;
    FakeHeap heap;
    AppHost host{ stage, heap, NO_APPS };
    AppDescription app = fixture_app("greedy");
    app.create = create_nosy;
    app.buffers = &PICTURE;
    app.buffer_count = 1;
    spoil(heap, app);
    LvglShortage shortage;
    EXPECT_FALSE(host.open(app));
    EXPECT_EQ(shortage.refused(), 0);
    EXPECT_EQ(heap.held(), 0u);
    EXPECT_EQ(lv_obj_get_child_count(stage.tile), 0u);
}

TEST(app_refused_for_its_memory_asks_lvgl_for_none)
{
    expect_refused_without_lvgl([](FakeHeap &heap, AppDescription &app) {
        app.min_free_internal = 40 * 1024;
        heap.ram = { 31 * 1024, 20 * 1024 };
    });
    expect_refused_without_lvgl([](FakeHeap &heap, AppDescription &) { heap.large_blocks = 0; });
    expect_refused_without_lvgl([](FakeHeap &heap, AppDescription &) { heap.large_blocks = 1; });
    expect_refused_without_lvgl([](FakeHeap &heap, AppDescription &) { heap.largest_large = 0; });
}
#endif /* LVGL_HOST_TEST */
