#if defined(LVGL_HOST_TEST)
/**
 * @file  app_page_test.cpp
 * @brief The page with a title bar: where its content is, and whose the keys are when a page comes or goes.
 */
#include "titled_page.h"
#include "tools/host_test.h"
#include "ui_kit/page_slide.h"

TEST(content_is_all_that_the_title_bar_leaves)
{
    for (const Board board : ALL_BOARDS) {
        const OnBoard on(board);
        TitledPage page;
        const lv_area_t content = TitledPage::place(page.content);
        EXPECT_EQ(content.x1, 0);
        EXPECT_EQ(content.y1, ui_title_bar_height());
        EXPECT_EQ(content.x2, page.width() - 1);
        EXPECT_EQ(content.y2, page.height() - 1);
        EXPECT_TRUE(ui_page_of(page.content) == page.page);
        EXPECT_TRUE(ui_page_back_button(page.page) == page.back());
    }
}

TEST(widgets_of_the_content_are_below_each_other_and_away_from_the_round_corners)
{
    for (const Board board : ALL_BOARDS) {
        const OnBoard on(board);
        const bool is_watch = board == Board::Ultra || board == Board::UltraOnItsSide;
        TitledPage page;
        lv_obj_t *const first = lv_button_create(page.content), *const second = lv_button_create(page.content);
        lv_obj_set_width(first, LV_PCT(100));
        page.screen.run(50);
        EXPECT_EQ(TitledPage::place(first).x1, is_watch ? 24 : 8);
        EXPECT_EQ(TitledPage::place(first).x2, page.width() - 1 - (is_watch ? 24 : 8));
        EXPECT_EQ(TitledPage::place(first).y1, ui_title_bar_height() + 8);
        EXPECT_EQ(TitledPage::place(second).y1 - TitledPage::place(first).y2 - 1, is_watch ? 12 : 8);
    }
}

/* It is what goes over a page that must not move the page below. */
TEST(content_scrolls_and_its_page_does_not)
{
    TitledPage page;
    lv_obj_set_height(lv_obj_create(page.content), 2 * page.height());
    page.screen.press(page.screen.finger, 200, 400);
    page.screen.slide(page.screen.finger, 0, -200, 200);
    page.screen.lift(page.screen.finger);
    page.screen.run(500);
    EXPECT_TRUE(lv_obj_get_scroll_y(page.content) > 100);
    EXPECT_FALSE(lv_obj_has_flag(page.page, LV_OBJ_FLAG_SCROLLABLE));
    EXPECT_EQ(TitledPage::place(page.bar).y1, 0);
}

TEST(new_page_takes_the_keys_from_what_had_them)
{
    TitledPage below;
    lv_obj_t *const button = lv_button_create(below.content);
    lv_group_set_editing(below.screen.group, true);
    TitledPage page;
    EXPECT_TRUE(lv_obj_get_group(button) == nullptr);
    EXPECT_FALSE(lv_group_get_editing(page.screen.group));
}

TEST(destroyed_page_is_gone_and_leaves_the_keys_to_nobody)
{
    TitledPage page;
    lv_obj_t *const outside = lv_button_create(lv_screen_active());
    lv_group_set_editing(page.screen.group, true);
    ui_destroy_app_page(page.content);
    EXPECT_FALSE(ui_exists(page.page));
    EXPECT_EQ(lv_group_get_obj_count(page.screen.group), 0u);
    EXPECT_FALSE(lv_group_get_editing(page.screen.group));
    lv_obj_delete(outside);
    ui_destroy_app_page(nullptr);
}

TEST(page_comes_and_goes_without_a_default_group)
{
    TitledPage page;
    lv_group_set_default(nullptr);
    lv_obj_t *const content = ui_create_app_page(page.content, "Over it", nullptr);
    lv_obj_t *const over = static_cast<lv_obj_t *>(lv_obj_get_user_data(content));
    EXPECT_TRUE(ui_page_of(content) == over);
    ui_destroy_app_page(content);
    EXPECT_FALSE(ui_exists(over));
}

TEST(title_bar_hides_after_three_seconds_only_where_that_is_set)
{
    for (const bool hides : { false, true }) {
        const TitleBarsGet get(0, 0, hides);
        TitledPage page;
        page.screen.run(2800);
        EXPECT_FALSE(lv_obj_has_flag(page.bar, LV_OBJ_FLAG_HIDDEN));
        page.screen.run(300);
        EXPECT_EQ(lv_obj_has_flag(page.bar, LV_OBJ_FLAG_HIDDEN), hides);
    }
}
#endif /* LVGL_HOST_TEST */
