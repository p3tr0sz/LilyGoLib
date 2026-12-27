#if defined(LVGL_HOST_TEST)
/**
 * @file  parked_focus_test.cpp
 * @brief What an encoder or a key reaches while a SubPage lies over the page of the app, and after it.
 */
#include "app_page.h"
#include "tools/host_test.h"
#include "ui_kit/page_slide.h"
#include "ui_kit/sub_page.h"

static lv_obj_t *s_on_sub_page = nullptr;

static void add_button(lv_obj_t *content) { s_on_sub_page = lv_button_create(content); }

static lv_obj_t *focused(const AppPage &app) { return lv_group_get_focused(app.screen.group); }

TEST(focus_is_on_the_sub_page_and_returns_to_the_widget_that_had_it)
{
    AppPage app;
    SubPage page;
    lv_group_focus_obj(app.other_button);
    page.open(app.button, "Title", add_button);
    app.screen.run(SLIDE_MS);
    lv_group_focus_obj(s_on_sub_page);
    for (int i = 0; i < 4; i++) {
        lv_group_focus_next(app.screen.group);
        EXPECT_TRUE(focused(app) != app.button && focused(app) != app.other_button);
    }
    page.close();
    EXPECT_TRUE(focused(app) == app.other_button);
    lv_group_focus_next(app.screen.group);
    app.screen.run(SLIDE_MS);
    EXPECT_TRUE(focused(app) != nullptr && focused(app) != app.other_button);
}

TEST(focus_goes_to_another_widget_when_its_own_was_deleted_meanwhile)
{
    AppPage app;
    SubPage page;
    lv_group_focus_obj(app.other_button);
    page.open(app.button, "Title", add_button);
    lv_obj_delete(app.other_button);
    page.close();
    EXPECT_TRUE(focused(app) != nullptr);
    app.screen.run(SLIDE_MS);
    EXPECT_TRUE(focused(app) != nullptr);
}

TEST(focus_returns_page_by_page)
{
    AppPage app;
    SubPage lower, upper;
    lv_group_focus_obj(app.button);
    lower.open(app.button, "Lower", add_button);
    lv_obj_t *on_lower = s_on_sub_page;
    lv_group_focus_obj(on_lower);
    upper.open(on_lower, "Upper", add_button);
    upper.close();
    EXPECT_TRUE(focused(app) == on_lower);
    lower.close();
    EXPECT_TRUE(focused(app) == app.button);
}

/* The shell chose it, and gives it the encoder after a message. */
TEST(focus_has_the_same_default_group_all_the_time)
{
    AppPage app;
    SubPage page;
    page.open(app.button, "Title", add_button);
    EXPECT_TRUE(lv_group_get_default() == app.screen.group);
    page.close();
    EXPECT_TRUE(lv_group_get_default() == app.screen.group);
}

TEST(focus_is_left_alone_when_the_app_closes_with_a_sub_page_open)
{
    AppPage app;
    auto page = std::make_unique<SubPage>();
    page->open(app.button, "Title", add_button);
    app.close([&] { page.reset(); });
    EXPECT_EQ(lv_group_get_obj_count(app.screen.group), 0u);
}
TEST(focus_comes_back_when_somebody_else_deletes_the_sub_page)
{
    AppPage app;
    SubPage page;
    lv_group_focus_obj(app.other_button);
    page.open(app.button, "Title", add_button);
    app.screen.run(SLIDE_MS);
    lv_obj_delete(ui_page_of(page.content()));
    EXPECT_TRUE(focused(app) == app.other_button);
    EXPECT_TRUE(lv_obj_get_group(app.button) == app.screen.group);
}

TEST(focus_comes_back_after_a_page_that_could_not_be_built)
{
    AppPage app;
    SubPage page;
    lv_group_focus_obj(app.other_button);
    EXPECT_FALSE(page.open(app.button, "Title", [](lv_obj_t *content) {
        lv_button_create(content);
        throw std::bad_alloc();
    }));
    EXPECT_TRUE(focused(app) == app.other_button);
    lv_group_focus_next(app.screen.group);
    EXPECT_TRUE(focused(app) == app.button);
}

/* An encoder shows where it is, a finger does not. */
TEST(focus_that_was_shown_is_shown_again)
{
    AppPage app;
    SubPage page;
    lv_group_focus_obj(app.other_button);
    lv_obj_add_state(app.other_button, LV_STATE_FOCUS_KEY);
    page.open(app.button, "Title", add_button);
    app.screen.run(SLIDE_MS);
    page.close();
    EXPECT_TRUE(lv_obj_has_state(app.other_button, LV_STATE_FOCUS_KEY));
}

static void count_cb(lv_event_t *event) { ++*static_cast<int *>(lv_event_get_user_data(event)); }

static void count_focus(AppPage &app, int &times)
{
    lv_obj_add_event_cb(app.button, count_cb, LV_EVENT_FOCUSED, &times);
    lv_obj_add_event_cb(app.other_button, count_cb, LV_EVENT_FOCUSED, &times);
}

TEST(focus_does_not_pass_through_the_widgets_below_when_a_sub_page_opens)
{
    int times = 0;
    AppPage app;
    SubPage page;
    lv_group_focus_obj(app.other_button);
    count_focus(app, times);
    page.open(app.button, "Title", add_button);
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(times, 0);
}

/* Nothing of the page hears more than LV_EVENT_DELETE then (ui_kit/release_page.cpp). */
TEST(focus_does_not_pass_through_the_widgets_below_when_the_app_closes)
{
    int times = 0;
    AppPage app;
    auto page = std::make_unique<SubPage>();
    page->open(app.button, "Title", add_button);
    app.screen.run(SLIDE_MS);
    count_focus(app, times);
    app.close([&] { page.reset(); });
    EXPECT_EQ(times, 0);
}
#endif /* LVGL_HOST_TEST */
