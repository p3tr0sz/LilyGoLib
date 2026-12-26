#if defined(LVGL_HOST_TEST)
/**
 * @file  closing_while_typing_test.cpp
 * @brief An app that goes while the keyboard on the screen shows. The keyboard and the card with the field are
 *        above everything then and not on the page, and still end and go as if they were.
 */
#include "nosy_app.h"
#include "ui_kit/keyboard.h"

#include <new>

static ui_soft_keyboard_lift_t s_lift;
static lv_obj_t *s_card, *s_keyboard;

static void hide() { ui_soft_keyboard_hide(s_keyboard, &s_lift); }

static void show()
{
    lv_group_focus_obj(s_app->field);
    ui_soft_keyboard_show(s_keyboard, s_app->field, s_card, &s_lift);
}

static void make_keyboard()
{
    s_lift = ui_soft_keyboard_lift_t();
    s_card = lv_obj_create(s_app->root);
    lv_obj_set_size(s_card, 300, 140);
    lv_obj_set_parent(s_app->field, s_card);
    s_keyboard = lv_keyboard_create(s_app->root);
    s_app->listen_to(s_keyboard);
    lv_obj_add_flag(s_keyboard, LV_OBJ_FLAG_HIDDEN);
}

/* Hides the keyboard when the field loses the focus, and first thing when the app goes. */
static NosyScript hiding_script()
{
    NosyScript script;
    script.on_build = make_keyboard;
    script.on_field_event = [](lv_event_code_t code) {
        if (code == LV_EVENT_DEFOCUSED) hide();
    };
    script.on_end = hide;
    return script;
}

/* An open app with the keyboard showing. After the close nothing of it is left on the top layer. */
class TypingApp : public OpenApp {
public:
    explicit TypingApp(NosyScript script = hiding_script()) : OpenApp(script)
    {
        others_ = lv_obj_get_child_count(lv_layer_top());
        show();
        stage.screen.run(200);
        s_heard.alive.clear();
    }
    ~TypingApp() { EXPECT_EQ(lv_obj_get_child_count(lv_layer_top()), others_); }

    void press(lv_obj_t *widget)
    {
        lv_area_t area;
        lv_obj_get_coords(widget, &area);
        stage.screen.press(stage.screen.finger, area.x1 + 30, area.y1 + 30);
        EXPECT_TRUE(lv_obj_has_state(widget, LV_STATE_PRESSED));
        s_heard.alive.clear();
    }

private:
    uint32_t others_;
};

TEST(closing_while_typing_ends_the_focus_of_the_field)
{
    TypingApp open;
    EXPECT_TRUE(lv_obj_has_state(s_app->field, LV_STATE_FOCUSED));
    open.close();
    EXPECT_TRUE(s_heard.while_alive(LV_EVENT_DEFOCUSED) > 0);
}

/* The message has its own group then, which is the default one. */
TEST(closing_while_typing_below_a_message_of_the_shell)
{
    TypingApp open;
    lv_group_t *message_group = lv_group_create();
    lv_group_set_default(message_group);
    open.close();
    EXPECT_TRUE(s_heard.while_alive(LV_EVENT_DEFOCUSED) > 0);
    lv_group_delete(message_group);
}

/* Nothing on the page is in the group of the app then, only what is on the card. */
TEST(closing_below_a_message_with_only_the_card_in_the_group_of_the_app)
{
    TypingApp open;
    lv_group_t *group = open.stage.screen.group;
    lv_obj_t *beside_it = lv_switch_create(s_card);
    s_app->listen_to(beside_it);
    lv_group_remove_all_objs(group);
    lv_group_add_obj(group, s_app->field);
    lv_group_add_obj(group, beside_it);
    lv_group_focus_obj(beside_it);
    show();
    lv_group_t *message_group = lv_group_create();
    lv_group_set_default(message_group);
    open.close();
    lv_group_delete(message_group);
}

TEST(closing_while_typing_with_a_finger_on_the_field)
{
    TypingApp open;
    open.press(s_app->field);
    open.close();
    EXPECT_TRUE(s_heard.while_alive(LV_EVENT_INDEV_RESET) > 0);
}

TEST(closing_while_typing_with_a_finger_on_the_keyboard)
{
    TypingApp open;
    open.press(s_keyboard);
    open.close();
    EXPECT_TRUE(s_heard.while_alive(LV_EVENT_INDEV_RESET) > 0);
}

/* What an app does that leaves the keyboard to the page. */
TEST(closing_while_typing_in_an_app_that_never_hides_the_keyboard)
{
    NosyScript script;
    script.on_build = make_keyboard;
    TypingApp open(script);
    open.press(s_app->field);
    open.close();
}

static void close_by_key(lv_event_code_t key)
{
    TypingApp open;
    lv_obj_add_event_cb(s_keyboard, [](lv_event_t *) { s_app->closer.close(); }, key, nullptr);
    open.close_by([key] { lv_obj_send_event(s_keyboard, key, nullptr); });
}

TEST(closing_from_the_ready_key_of_the_keyboard) { close_by_key(LV_EVENT_READY); }
TEST(closing_from_the_cancel_key_of_the_keyboard) { close_by_key(LV_EVENT_CANCEL); }

TEST(closing_after_a_build_that_failed_with_the_keyboard_showing)
{
    LvglStage stage;
    FakeHeap heap;
    AppHost host{ stage, heap, NO_APPS };
    AppDescription app = fixture_app("greedy");
    app.create = create_nosy;
    const uint32_t others = lv_obj_get_child_count(lv_layer_top());
    s_heard = Heard();
    s_script = hiding_script();
    s_script.on_build = [] {
        make_keyboard();
        show();
        throw std::bad_alloc();
    };
    host.open(app);
    EXPECT_EQ(stage.stopped, 1);
    EXPECT_EQ(s_heard.destroyed, 1);
    EXPECT_EQ(lv_obj_get_child_count(lv_layer_top()), others);
    stage.screen.run(500);
    EXPECT_EQ(s_heard.after_the_end.size(), 0u);
}
#endif /* LVGL_HOST_TEST */
