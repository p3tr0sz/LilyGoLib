#if defined(LVGL_HOST_TEST)
/**
 * @file  repeated_build_test.cpp
 * @brief A part that is drawn again and again without memory: the person is told once, until it has worked.
 */
#include "app_on_page.h"
#include "app_page.h"
#include "tools/host_test.h"
#include "ui_kit/made.h"
#include "ui_kit/repeated_build.h"

static constexpr size_t ENOUGH_FOR_A_MESSAGE = 12 * 1024;

static void add_row(lv_obj_t *parent) { ui_made(lv_label_create(parent)); }

static bool is_person_told() { return find_text(lv_layer_top(), "Not enough memory") != nullptr; }
static void forget_toast() { ScriptedScreen::get().run(2000); }

TEST(repeated_build_tells_of_missing_memory_once_until_it_has_worked)
{
    AppPage app;
    RepeatedBuild build;
    const uint32_t before = lv_obj_get_child_count(app.content);
    for (uint32_t shortages = 1; shortages <= 2; shortages++) {
        {
            LvglShortage shortage;
            shortage.allow(ENOUGH_FOR_A_MESSAGE);
            for (int time = 0; time < 3; time++) {
                forget_toast();
                EXPECT_FALSE(build.try_on(app.content, add_row));
                EXPECT_EQ(is_person_told(), time == 0);
            }
            EXPECT_EQ(shortage.refused(), 0);
        }
        forget_toast();
        EXPECT_TRUE(build.try_on(app.content, add_row));
        EXPECT_FALSE(is_person_told());
        EXPECT_EQ(lv_obj_get_child_count(app.content), before + shortages);
    }
}

TEST(repeated_build_asks_for_the_room_it_is_given)
{
    AppPage app;
    RepeatedBuild build;
    LvglShortage shortage;
    shortage.allow(UI_ROOM_FOR_PART + 1024);
    EXPECT_FALSE(build.try_on(app.content, add_row, 2 * UI_ROOM_FOR_PART));
    EXPECT_FALSE(build.try_on(app.content, add_row, 2 * UI_ROOM_FOR_PART));
    EXPECT_TRUE(build.try_on(app.content, add_row));
}

TEST(repeated_build_that_fails_half_way_leaves_what_was_there)
{
    AppPage app;
    RepeatedBuild build;
    forget_toast();
    const uint32_t before = lv_obj_get_child_count(app.content);
    EXPECT_FALSE(build.try_on(app.content, [](lv_obj_t *parent) {
        add_row(parent);
        throw std::bad_alloc();
    }));
    EXPECT_TRUE(is_person_told());
    EXPECT_EQ(lv_obj_get_child_count(app.content), before);
    EXPECT_TRUE(build.try_on(app.content, add_row));
}

/* There is room each time, so the question before the build does not hold it back. */
TEST(repeated_build_that_fails_half_way_each_time_tells_it_once)
{
    AppPage app;
    RepeatedBuild build;
    for (int time = 0; time < 3; time++) {
        forget_toast();
        EXPECT_FALSE(build.try_on(app.content, [](lv_obj_t *parent) {
            add_row(parent);
            throw std::bad_alloc();
        }));
        EXPECT_EQ(is_person_told(), time == 0);
    }
}
#endif /* LVGL_HOST_TEST */
