#if defined(LVGL_HOST_TEST)
/**
 * @file  hold_parts_test.cpp
 * @brief hold_to_confirm() on a control with a part that takes the finger itself and passes its events up, as a row with
 *        a switch does: a tap on that part does not act either, with memory for the hold or without.
 */
#include "app_page.h"
#include "tools/host_test.h"
#include "ui_kit/hold_to_confirm.h"

static int s_actions, s_hints;
static const HoldSurroundings SURROUNDINGS = { [] {}, [](const char *) { s_hints++; }, [](lv_obj_t *) { return false; } };

struct Row {
    AppPage app;
    lv_obj_t *row = lv_button_create(app.content), *part = lv_obj_create(row), *deep = lv_obj_create(part);

    Row()
    {
        s_actions = s_hints = 0;
        lv_obj_set_size(row, 300, 100);
        lv_obj_set_size(part, 150, 90);
        lv_obj_set_size(deep, 60, 60);
        lv_group_add_obj(app.screen.group, part);
        for (lv_obj_t *passes_on : { part, deep }) lv_obj_add_flag(passes_on, LV_OBJ_FLAG_EVENT_BUBBLE);
        lv_obj_add_event_cb(row, [](lv_event_t *) { s_actions++; }, LV_EVENT_CLICKED, nullptr);
        app.screen.run(50);
    }

    void press(lv_obj_t *widget, uint32_t ms)
    {
        lv_area_t area;
        lv_obj_get_coords(widget, &area);
        app.screen.press(app.screen.finger, (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2);
        app.screen.run(ms);
        app.screen.lift(app.screen.finger);
        app.screen.run(50);
    }
};

TEST(control_with_a_part_that_takes_the_finger_needs_the_hold_there_too)
{
    Row row;
    hold_to_confirm(row.row, "Hold", SURROUNDINGS);
    for (lv_obj_t *widget : { row.part, row.deep }) row.press(widget, 100);
    EXPECT_EQ(s_actions, 0);
    EXPECT_EQ(s_hints, 2);
}

TEST(control_without_memory_for_the_hold_does_nothing_through_its_parts)
{
    Row row;
    {
        LvglShortage shortage;
        hold_to_confirm(row.row, "Hold", SURROUNDINGS);
    }
    for (lv_obj_t *widget : { row.row, row.part, row.deep }) row.press(widget, 1500);
    EXPECT_EQ(s_actions, 0);
    EXPECT_EQ(s_hints, 0);
    EXPECT_TRUE(lv_obj_get_group(row.row) == nullptr && lv_obj_get_group(row.part) == nullptr);
    EXPECT_TRUE(lv_obj_get_group(row.app.button) == row.app.screen.group);
}
#endif /* LVGL_HOST_TEST */
