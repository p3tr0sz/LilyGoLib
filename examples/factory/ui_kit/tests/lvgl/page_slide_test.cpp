#if defined(LVGL_HOST_TEST)
/**
 * @file  page_slide_test.cpp
 * @brief Pages over pages: which one is meant, which one lies on top, and that one goes only once.
 */
#include "app_page.h"
#include "tools/host_test.h"
#include "ui_kit/page_slide.h"

static lv_obj_t *page_of(lv_obj_t *content) { return static_cast<lv_obj_t *>(lv_obj_get_user_data(content)); }

TEST(page_of_a_widget_is_the_nearest_one)
{
    AppPage app;
    lv_obj_t *content = ui_push_page(app.button, "Title");
    lv_obj_t *deep = lv_obj_create(lv_obj_create(content));
    EXPECT_TRUE(ui_page_of(deep) == page_of(content));
    EXPECT_TRUE(ui_page_of(page_of(content)) == page_of(content));
    EXPECT_TRUE(ui_page_of(app.button) == app.page());
    EXPECT_TRUE(ui_page_of(lv_layer_top()) == nullptr);
}

TEST(page_goes_over_the_one_below_when_its_own_is_leaving)
{
    AppPage app;
    lv_obj_t *content = ui_push_page(app.button, "Title");
    lv_obj_t *widget = lv_obj_create(content);
    EXPECT_TRUE(ui_page_to_cover(widget) == page_of(content));
    ui_pop_page(content);
    EXPECT_TRUE(ui_is_page_leaving(page_of(content)));
    EXPECT_TRUE(ui_page_to_cover(widget) == app.page());
    lv_obj_t *next = ui_push_page(widget, "Next");
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 1u);
    EXPECT_FALSE(ui_is_page_leaving(page_of(next)));
}

TEST(page_goes_over_the_screen_when_there_is_none)
{
    AppPage app;
    EXPECT_TRUE(ui_page_to_cover(lv_screen_active()) == lv_screen_active());
}

TEST(page_is_covered_until_the_one_over_it_leaves)
{
    AppPage app;
    EXPECT_FALSE(ui_is_page_covered(app.page()));
    lv_obj_t *content = ui_push_page(app.button, "Title");
    EXPECT_TRUE(ui_is_page_covered(app.page()));
    EXPECT_FALSE(ui_is_page_covered(page_of(content)));
    ui_pop_page(content);
    EXPECT_FALSE(ui_is_page_covered(app.page()));
}

TEST(page_popped_twice_goes_once_and_takes_no_more_taps)
{
    AppPage app;
    int taps = 0;
    lv_obj_t *content = ui_push_page(app.button, "Title");
    lv_obj_t *button = lv_button_create(content);
    lv_obj_set_size(button, LV_PCT(100), LV_PCT(100));
    lv_obj_add_event_cb(button, [](lv_event_t *event) { ++*static_cast<int *>(lv_event_get_user_data(event)); }, LV_EVENT_CLICKED, &taps);
    app.screen.run(SLIDE_MS);
    ui_slide_page_out(page_of(content), 200);
    ui_pop_page(content);
    app.screen.press(app.screen.finger, 200, 300);
    app.screen.lift(app.screen.finger);
    EXPECT_EQ(taps, 0);
    EXPECT_EQ(app.pages_over(), 1u);
    app.screen.run(200 + SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
}

TEST(page_pushed_goes_back_with_its_back_button)
{
    AppPage app;
    ui_push_page(app.button, "Title");
    app.screen.run(SLIDE_MS);
    go_back();
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
}
/* As the back swipe leaves it. */
TEST(page_moved_by_a_finger_leaves_from_where_it_is)
{
    AppPage app;
    lv_obj_t *page = page_of(ui_push_page(app.button, "Title"));
    app.screen.run(SLIDE_MS);
    lv_obj_set_x(page, 150);
    ui_slide_page_out(page, 0);
    app.screen.run(20);
    EXPECT_TRUE(lv_obj_get_style_x(page, LV_PART_MAIN) >= 150);
}

TEST(page_that_leaves_takes_no_back_swipe_and_does_not_start_again)
{
    AppPage app;
    lv_obj_t *content = ui_push_page(app.button, "Title");
    app.screen.run(SLIDE_MS);
    ui_pop_page(content);
    EXPECT_TRUE(lv_obj_has_state(ui_page_back_button(page_of(content)), LV_STATE_DISABLED));
    app.screen.run(120);
    ui_pop_page(content);
    app.screen.run(100);
    EXPECT_EQ(app.pages_over(), 0u);
}

/* It lifts on the page below. */
TEST(page_that_goes_under_a_finger_leaves_no_tap_for_the_one_below)
{
    AppPage app;
    int taps = 0;
    lv_obj_t *content = ui_push_page(app.button, "Title");
    for (lv_obj_t *button : { app.button, lv_button_create(content) }) {
        lv_obj_set_size(button, LV_PCT(100), LV_PCT(100));
        lv_obj_add_event_cb(button, [](lv_event_t *event) { ++*static_cast<int *>(lv_event_get_user_data(event)); },
                            LV_EVENT_CLICKED, &taps);
    }
    app.screen.run(SLIDE_MS);
    app.screen.press(app.screen.finger, 200, 250);
    ui_pop_page(content);
    app.screen.run(SLIDE_MS);
    app.screen.lift(app.screen.finger);
    EXPECT_EQ(taps, 0);
}
#endif /* LVGL_HOST_TEST */
