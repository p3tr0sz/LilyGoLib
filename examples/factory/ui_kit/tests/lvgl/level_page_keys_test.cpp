#if defined(LVGL_HOST_TEST)
/**
 * @file  level_page_keys_test.cpp
 * @brief An encoder and keys move the bar of a level, and what lets it go then.
 */
#include "level_on_page.h"
#include "tools/host_test.h"

TEST(level_moved_by_keys_is_let_go_when_the_focus_goes_on)
{
    AppPage app;
    LevelOwner owner;
    const Felt felt;
    owner.open(app);
    const LevelWidgets level(app);
    level.key(LV_KEY_RIGHT);
    level.key(LV_KEY_RIGHT);
    level.key(LV_KEY_LEFT);
    EXPECT_EQ(owner.heard, " 11 12 11");
    lv_obj_t *const other = lv_button_create(lv_obj_get_parent(level.bar));
    lv_group_focus_obj(other);
    app.screen.run(5);
    EXPECT_EQ(owner.heard, " 11 12 11 =11");
    EXPECT_EQ(Felt::taps(), 0);
}

/* Whether LVGL got to run since the focus went on, or not. */
TEST(level_moved_by_keys_is_let_go_once_when_its_page_goes_right_after)
{
    for (uint32_t wait_ms : { 0, 50 }) {
        AppPage app;
        LevelOwner owner;
        owner.open(app);
        const LevelWidgets level(app);
        lv_obj_t *const other = lv_button_create(lv_obj_get_parent(level.bar));
        level.key(LV_KEY_RIGHT);
        lv_group_focus_obj(other);
        app.screen.run(wait_ms);
        go_back();
        EXPECT_EQ(owner.heard, " 11 =11");
        app.screen.run(SLIDE_MS);
        EXPECT_EQ(owner.heard, " 11 =11");
    }
}

TEST(level_moved_by_keys_without_memory_is_let_go_when_its_page_goes)
{
    AppPage app;
    LevelOwner owner;
    owner.open(app);
    const LevelWidgets level(app);
    lv_obj_t *const other = lv_button_create(lv_obj_get_parent(level.bar));
    level.key(LV_KEY_RIGHT);
    {
        const LvglShortage shortage;
        lv_group_focus_obj(other);
        EXPECT_EQ(shortage.refused(), 0);
    }
    app.screen.run(50);
    EXPECT_EQ(owner.heard, " 11");
    owner.page.close();
    EXPECT_EQ(owner.heard, " 11 =11");
}

TEST(level_moved_with_the_encoder_is_let_go_by_a_press)
{
    AppPage app;
    LevelOwner owner;
    owner.open(app);
    const LevelWidgets level(app);
    level.key(LV_KEY_LEFT);
    lv_group_set_editing(app.screen.group, true);
    app.screen.press(app.screen.encoder);
    app.screen.lift(app.screen.encoder);
    EXPECT_EQ(owner.heard, " 9 =9");
    EXPECT_FALSE(lv_group_get_editing(app.screen.group));
}

TEST(level_page_of_an_encoder_gives_the_focus_back)
{
    AppPage app;
    LevelOwner owner;
    lv_group_focus_obj(app.other_button);
    owner.open(app);
    EXPECT_TRUE(lv_obj_get_group(LevelWidgets(app).bar) == app.screen.group);
    LevelWidgets(app).key(LV_KEY_RIGHT);
    go_back();
    EXPECT_EQ(owner.heard, " 11 =11");
    EXPECT_TRUE(lv_group_get_focused(app.screen.group) == app.other_button);
}

TEST(level_moved_with_the_encoder_is_let_go_by_a_long_press)
{
    AppPage app;
    LevelOwner owner;
    owner.open(app);
    const LevelWidgets level(app);
    lv_button_create(lv_obj_get_parent(level.bar));         /* LVGL keeps editing where the focus cannot go on */
    level.key(LV_KEY_LEFT);
    lv_group_set_editing(app.screen.group, true);
    app.screen.run(5);
    owner.heard.clear();
    lv_group_send_data(app.screen.group, LV_KEY_LEFT);
    EXPECT_EQ(owner.heard, " 8");
    app.screen.press(app.screen.encoder);
    app.screen.run(700);
    EXPECT_FALSE(lv_group_get_editing(app.screen.group));
    EXPECT_EQ(owner.heard, " 8 =8");
    app.screen.lift(app.screen.encoder);
    EXPECT_EQ(owner.heard, " 8 =8");
}

/* It waited and was let go: what waits then is over, and a finger that drags the bar next lets it go by lifting. */
TEST(level_dragged_after_the_focus_went_on_is_let_go_when_the_finger_lifts)
{
    AppPage app;
    LevelOwner owner;
    owner.open(app);
    const LevelWidgets level(app);
    lv_obj_t *const other = lv_button_create(lv_obj_get_parent(level.bar));
    level.key(LV_KEY_RIGHT);
    lv_group_focus_obj(other);
    app.screen.run(100);
    EXPECT_EQ(owner.heard, " 11 =11");
    level.drag(80);
    EXPECT_EQ(times_let_go(owner.heard), 1);
    level.lift();
    EXPECT_EQ(times_let_go(owner.heard), 2);
}
#endif /* LVGL_HOST_TEST */
