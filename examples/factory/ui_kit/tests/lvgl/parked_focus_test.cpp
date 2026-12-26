#if defined(LVGL_HOST_TEST)
/**
 * @file  parked_focus_test.cpp
 * @brief What an encoder or a key reaches while a SubPage lies over the page of the app, and after it.
 */
#include "app_page.h"
#include "tools/host_test.h"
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

/* The message box of the shell remembers it while it is open. */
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
#endif /* LVGL_HOST_TEST */
