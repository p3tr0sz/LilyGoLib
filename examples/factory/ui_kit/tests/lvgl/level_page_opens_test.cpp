#if defined(LVGL_HOST_TEST)
/**
 * @file  level_page_opens_test.cpp
 * @brief The page of a level fits on every board, and opens whole or not at all, whichever memory runs out.
 */
#include "core/memory/tests/allocation_control.h"
#include "level_on_page.h"
#include "tools/host_test.h"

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

/* Where LVGL draws the knob of a bar. */
static lv_area_t drawn_knob(ScriptedScreen &screen, lv_obj_t *bar)
{
    lv_area_t knob{};
    lv_obj_add_flag(bar, LV_OBJ_FLAG_SEND_DRAW_TASK_EVENTS);
    lv_obj_add_event_cb(bar, [](lv_event_t *event) {
        lv_draw_task_t *const task = lv_event_get_draw_task(event);
        if (!task) return;                          /* a bar says it once more after its indicator */
        const auto *const what = static_cast<const lv_draw_dsc_base_t *>(lv_draw_task_get_draw_dsc(task));
        if (what->part == LV_PART_KNOB) lv_draw_task_get_area(task, static_cast<lv_area_t *>(lv_event_get_user_data(event)));
    }, LV_EVENT_DRAW_TASK_ADDED, &knob);
    lv_obj_invalidate(bar);
    screen.run(50);
    lv_obj_remove_event_cb_with_user_data(bar, nullptr, &knob);
    return knob;
}

/* At either end it stands out over the bar, and LVGL draws nothing of it outside of the content. */
TEST(level_knob_is_seen_whole_at_both_ends_on_a_small_screen)
{
    lv_display_set_resolution(nullptr, 240, 240);
    for (const int32_t value : { EFFECTS.min, EFFECTS.max }) {
        AppPage app;
        LevelOwner owner;
        owner.open(app, value);
        const LevelWidgets level(app);
        lv_area_t room;
        lv_obj_get_coords(lv_obj_get_parent(level.bar), &room);
        const lv_area_t knob = drawn_knob(app.screen, level.bar);
        EXPECT_TRUE(lv_area_get_width(&knob) > lv_obj_get_height(level.bar));
        EXPECT_TRUE(knob.x1 >= room.x1 && knob.x2 <= room.x2);
    }
    lv_display_set_resolution(nullptr, 410, 502);
}

TEST(level_page_opens_whole_or_not_at_all_whatever_memory_is_left)
{
    AppPage app;
    LevelOwner owner;
    size_t needed;
    {
        LvglShortage plenty;
        plenty.allow(SIZE_MAX / 2);
        owner.open(app);
        needed = plenty.most_held();
        owner.page.close();
        app.screen.run(SLIDE_MS);
    }
    EXPECT_TRUE(needed <= SubPage::ROOM);
    for (size_t left = 0; left <= SubPage::ROOM; left += SubPage::ROOM / 16) {
        LvglShortage shortage;
        shortage.allow(left);
        const bool is_open = owner.open(app);
        EXPECT_EQ(is_open, owner.page.is_open());
        EXPECT_EQ(app.pages_over(), is_open ? 1u : 0u);
        EXPECT_EQ(shortage.refused(), 0);
        owner.page.close();
        app.screen.run(SLIDE_MS);
    }
}

TEST(level_page_leaves_nothing_whenever_new_gets_no_memory)
{
    AppPage app;
    bool is_open = false;
    int refused = 0;
    for (size_t enough = 0; !is_open && enough < 100; enough++) {
        LevelOwner owner;
        {
            const NoMemory after(enough);
            is_open = owner.page.open(app.button, "A title too long for the small buffer of a string", EFFECTS, 5);
        }
        refused += !is_open;
        EXPECT_EQ(is_open, owner.page.is_open());
        app.screen.run(SLIDE_MS);
        EXPECT_EQ(app.pages_over(), is_open ? 1u : 0u);
        EXPECT_EQ(owner.heard, "");
    }
    EXPECT_TRUE(is_open && refused > 3);
}
#endif /* LVGL_HOST_TEST */
