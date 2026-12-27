#if defined(LVGL_HOST_TEST)
/**
 * @file  level_page_test.cpp
 * @brief The page of a level: what its owner hears of a tap, a held button and a dragged bar, and that a value on the
 *        move is let go once, however the move ends.
 */
#include "level_on_page.h"
#include "tools/host_test.h"

TEST(level_tapped_is_tried_and_let_go_at_once)
{
    AppPage app;
    LevelOwner owner;
    const Felt felt;
    EXPECT_TRUE(owner.open(app));
    const LevelWidgets level(app);
    EXPECT_EQ(level.text(), "10");
    level.tap(level.plus);
    EXPECT_EQ(owner.heard, " 16 =16");
    EXPECT_EQ(Felt::taps(), 1);
    EXPECT_EQ(level.text(), "16");
    EXPECT_EQ(lv_slider_get_value(level.bar), 16);
    level.tap(level.minus);
    level.tap(level.minus);
    EXPECT_EQ(owner.heard, " 16 =16 10 =10 4 =4");
    EXPECT_EQ(Felt::taps(), 3);
}

/* Nothing to try and nothing to save, but the person feels the button. */
TEST(level_at_the_end_of_its_scale_stays_there_in_silence)
{
    AppPage app;
    LevelOwner owner;
    const Felt felt;
    owner.open(app, 115);
    const LevelWidgets level(app);
    level.tap(level.plus);
    EXPECT_EQ(owner.heard, " 117 =117");
    level.tap(level.plus);
    level.press(level.plus);
    app.screen.run(1500);
    level.lift();
    EXPECT_EQ(owner.heard, " 117 =117");
    EXPECT_EQ(Felt::taps(), 2);
}

TEST(level_button_held_goes_on_and_is_let_go_and_felt_once)
{
    AppPage app;
    LevelOwner owner;
    const Felt felt;
    owner.open(app);
    const LevelWidgets level(app);
    level.press(level.plus);
    app.screen.run(900);
    EXPECT_EQ(times_let_go(owner.heard), 0);
    EXPECT_EQ(Felt::taps(), 0);
    EXPECT_TRUE(owner.heard.rfind(" 16 22 28", 0) == 0);
    const std::string moved = owner.heard;
    level.lift();
    EXPECT_EQ(owner.heard, moved + " =" + level.text());
    EXPECT_EQ(Felt::taps(), 1);
    level.tap(level.minus);                     /* a tap after it counts again */
    EXPECT_EQ(times_let_go(owner.heard), 2);
}

TEST(level_dragged_is_let_go_and_felt_when_the_finger_lifts)
{
    AppPage app;
    LevelOwner owner;
    const Felt felt;
    owner.open(app);
    const LevelWidgets level(app);
    level.drag(100);
    EXPECT_TRUE(owner.heard.size() > 9);
    EXPECT_EQ(times_let_go(owner.heard), 0);
    app.screen.run(500);                        /* it rests on the bar */
    EXPECT_EQ(times_let_go(owner.heard), 0);
    EXPECT_EQ(Felt::taps(), 0);
    level.lift();
    EXPECT_EQ(end_of(owner.heard), " =" + level.text());
    EXPECT_EQ(times_let_go(owner.heard), 1);
    EXPECT_EQ(Felt::taps(), 1);
}

TEST(level_only_touched_is_not_heard)
{
    AppPage app;
    LevelOwner owner;
    const Felt felt;
    owner.open(app);
    const LevelWidgets level(app);
    level.drag(0);
    level.lift();
    EXPECT_EQ(owner.heard, "");
    EXPECT_EQ(Felt::taps(), 0);
}

/* As the old apps have it: they never vibrated for the bar. */
TEST(level_nobody_waits_for_is_felt_only_when_tapped)
{
    AppPage app;
    int moves = 0;
    LevelPage page({ [&](int32_t) { moves++; }, nullptr });
    const Felt felt;
    page.open(app.button, "Volume", { 0, 100 }, 50);
    app.screen.run(SLIDE_MS);
    const LevelWidgets level(app);
    level.drag(60);
    level.lift();
    EXPECT_TRUE(moves > 1);
    EXPECT_EQ(Felt::taps(), 0);
    level.tap(level.plus);
    EXPECT_EQ(Felt::taps(), 1);
}

/* What an accepted back swipe does that began on the button. */
TEST(level_is_let_go_when_the_touch_becomes_a_swipe)
{
    AppPage app;
    LevelOwner owner;
    owner.open(app);
    const LevelWidgets level(app);
    level.press(level.plus);
    app.screen.run(600);
    lv_indev_reset(app.screen.finger.device, nullptr);
    const std::string heard = owner.heard;
    EXPECT_EQ(times_let_go(heard), 1);
    go_back();
    level.lift();
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(owner.heard, heard);
}

TEST(level_on_the_move_is_let_go_when_its_page_goes)
{
    for (int way : { 0, 1, 2, 3 }) {
        AppPage app;
        LevelOwner owner;
        owner.open(app);
        const LevelWidgets level(app);
        level.drag(80);
        EXPECT_EQ(times_let_go(owner.heard), 0);
        const std::string text = level.text();
        if (way == 0) go_back();
        if (way == 1) owner.page.close();
        if (way == 2) EXPECT_TRUE(owner.page.open(app.button, "Again", EFFECTS, 50));
        if (way == 3) lv_obj_delete(lv_obj_get_child(app.page(), -1));
        const std::string heard = owner.heard;
        EXPECT_EQ(end_of(heard), " =" + text);
        app.screen.slide(app.screen.finger, -60, 0, 100);
        app.screen.lift(app.screen.finger);
        app.screen.run(SLIDE_MS);
        EXPECT_EQ(owner.heard, heard);
        EXPECT_EQ(owner.page.is_open(), way == 2);
    }
}

TEST(level_shown_from_elsewhere_is_not_heard)
{
    AppPage app;
    LevelOwner owner;
    owner.page.show(20);                        /* not open: nothing to show it on */
    owner.open(app, 500);
    const LevelWidgets level(app);
    EXPECT_EQ(level.text(), "117");
    owner.page.show(-5);
    EXPECT_EQ(level.text(), "1");
    EXPECT_EQ(lv_slider_get_value(level.bar), 1);
    owner.page.close();
    owner.page.show(20);
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(owner.heard, "");
}

/* Of a charger that knows only steps of 10. */
TEST(level_the_app_changes_while_it_moves_is_the_one_let_go)
{
    AppPage app;
    std::string let_go;
    LevelPage page({ [&](int32_t value) { page.show((value + 5) / 10 * 10); },
                     [&](int32_t value) { let_go += " " + std::to_string(value); } });
    page.open(app.button, "Current", { 0, 100 }, 50);
    app.screen.run(SLIDE_MS);
    const LevelWidgets level(app);
    level.tap(level.plus);
    EXPECT_EQ(let_go, " 60");
    level.drag(77);
    level.lift();
    EXPECT_EQ(level.text(), let_go.substr(let_go.rfind(' ') + 1) + "%");
    EXPECT_EQ(lv_slider_get_value(level.bar) % 10, 0);
}

TEST(level_page_fits_on_every_board)
{
    const int32_t sizes[][2] = { { 410, 502 }, { 240, 240 }, { 480, 222 } };
    for (const auto &size : sizes) {
        AppPage app;
        LevelOwner owner;
        lv_display_set_resolution(nullptr, size[0], size[1]);
        owner.open(app, 117);
        const LevelWidgets level(app);
        lv_obj_t *const content = lv_obj_get_parent(level.bar);
        lv_obj_update_layout(content);
        for (lv_obj_t *widget : { level.minus, level.number, level.plus, level.bar }) {
            lv_area_t area, room;
            lv_obj_get_coords(widget, &area);
            lv_obj_get_coords(content, &room);
            EXPECT_TRUE(area.x1 >= room.x1 && area.x2 <= room.x2 && area.y1 >= room.y1 && area.y2 <= room.y2);
        }
        /* The bar of the real page takes about 50 px of a small screen. */
        EXPECT_TRUE(lv_obj_get_height(level.plus) + lv_obj_get_height(level.bar) + 60 < size[1]);
        lv_display_set_resolution(nullptr, 410, 502);
    }
}
#endif /* LVGL_HOST_TEST */
