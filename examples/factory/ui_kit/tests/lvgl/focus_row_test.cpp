#if defined(LVGL_HOST_TEST)
/**
 * @file  focus_row_test.cpp
 * @brief Several SubPages, closed in any order: the encoder and the keys always reach the page opened last of those that
 *        are open, and after all of them the widget that had the focus before.
 */
#include "app_page.h"
#include "tools/host_test.h"
#include "ui_kit/page_slide.h"
#include "ui_kit/sub_page.h"

#include <algorithm>

static lv_obj_t *focused(const AppPage &app) { return lv_group_get_focused(app.screen.group); }

struct WithButton {
    lv_obj_t *button = nullptr;
    SubPage page;

    void open(lv_obj_t *from)
    {
        page.open(from, "Title", [this](lv_obj_t *content) { button = lv_button_create(content); });
    }
};

/* The focus is on the buttons of this page, and goes to no other. */
static bool reaches_only(const AppPage &app, lv_obj_t *button)
{
    for (int i = 0; i < 5; i++) {
        if (!focused(app) || ui_page_of(focused(app)) != ui_page_of(button)) return false;
        lv_group_focus_next(app.screen.group);
    }
    return lv_obj_get_group(button) == app.screen.group;
}

/* Side by side: all three were opened from the page of the app, and lie over each other all the same. */
static void close_in_this_order(const int (&order)[3], uint32_t wait_ms)
{
    AppPage app;
    WithButton pages[3];
    lv_group_focus_obj(app.other_button);
    for (WithButton &page : pages) page.open(app.button);
    app.screen.run(SLIDE_MS);
    EXPECT_TRUE(reaches_only(app, pages[2].button));
    for (int closed : order) {
        pages[closed].page.close();
        app.screen.run(wait_ms);
        const auto top = std::find_if(std::rbegin(pages), std::rend(pages),
                                      [](const WithButton &page) { return page.page.content() != nullptr; });
        if (top == std::rend(pages)) continue;
        EXPECT_TRUE(reaches_only(app, top->button));
        EXPECT_TRUE(lv_obj_get_group(app.button) != app.screen.group);
    }
    EXPECT_TRUE(focused(app) == app.other_button);
    EXPECT_TRUE(reaches_only(app, app.button));
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
}

static void close_in_this_order(const int (&order)[3])
{
    close_in_this_order(order, SLIDE_MS);
    close_in_this_order(order, 0);          /* while the last one still slides */
}

TEST(focus_after_three_pages_closed_first_second_third) { close_in_this_order({ 0, 1, 2 }); }
TEST(focus_after_three_pages_closed_first_third_second) { close_in_this_order({ 0, 2, 1 }); }
TEST(focus_after_three_pages_closed_second_first_third) { close_in_this_order({ 1, 0, 2 }); }
TEST(focus_after_three_pages_closed_second_third_first) { close_in_this_order({ 1, 2, 0 }); }
TEST(focus_after_three_pages_closed_third_first_second) { close_in_this_order({ 2, 0, 1 }); }
TEST(focus_after_three_pages_closed_third_second_first) { close_in_this_order({ 2, 1, 0 }); }

TEST(focus_comes_back_when_the_lower_of_two_pages_takes_the_upper_one_along)
{
    AppPage app;
    WithButton lower, upper;
    lv_group_focus_obj(app.other_button);
    lower.open(app.button);
    upper.open(lower.button);
    app.screen.run(SLIDE_MS);
    lower.page.close();
    EXPECT_TRUE(focused(app) == app.other_button);
    app.screen.run(SLIDE_MS);
    EXPECT_TRUE(focused(app) == app.other_button);
    EXPECT_TRUE(reaches_only(app, app.button));
}

/* Opened from a widget of the lowest one while another one lies on top: it goes with the lowest, that one stays. */
TEST(focus_stays_on_the_page_that_stays_when_two_around_it_go)
{
    AppPage app;
    WithButton lowest, beside, over_lowest;
    lv_group_focus_obj(app.other_button);
    lowest.open(app.button);
    beside.open(app.button);
    over_lowest.open(lowest.button);
    app.screen.run(SLIDE_MS);
    lowest.page.close();
    app.screen.run(SLIDE_MS);
    EXPECT_TRUE(over_lowest.page.content() == nullptr);
    EXPECT_TRUE(reaches_only(app, beside.button));
    beside.page.close();
    EXPECT_TRUE(focused(app) == app.other_button);
}

TEST(focus_goes_on_to_the_page_above_when_the_owner_of_one_goes)
{
    AppPage app;
    auto first = std::make_unique<WithButton>();
    WithButton second;
    lv_group_focus_obj(app.other_button);
    first->open(app.button);
    second.open(app.button);
    app.screen.run(SLIDE_MS);
    first.reset();
    EXPECT_TRUE(reaches_only(app, second.button));
    second.page.close();
    EXPECT_TRUE(focused(app) == app.other_button);
}

/* A page of the old kind is deleted with the SubPage that has the focus on it. The other one had it before, and stays. */
TEST(focus_goes_to_the_page_that_stays_when_an_old_page_takes_the_newest_along)
{
    AppPage app;
    WithButton beside, over_old;
    lv_group_focus_obj(app.other_button);
    lv_obj_t *old_content = ui_push_page(app.button, "Old");
    beside.open(app.button);
    over_old.open(old_content);
    app.screen.run(SLIDE_MS);
    ui_pop_page(old_content);
    app.screen.run(SLIDE_MS);
    EXPECT_TRUE(over_old.page.content() == nullptr);
    EXPECT_TRUE(reaches_only(app, beside.button));
}
#endif /* LVGL_HOST_TEST */
