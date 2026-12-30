#if defined(LVGL_HOST_TEST)
/**
 * @file  title_bar_test.cpp
 * @brief The bar on top of a page: where the title and the time are on each board, and that the time goes on.
 */
#include "label_text.h"
#include "titled_page.h"
#include "tools/host_test.h"
#include "ui_kit/fonts.h"

#include <string>

static bool is_in_the_middle(lv_obj_t *widget)
{
    const lv_area_t area = TitledPage::place(widget);
    return LV_ABS(area.x1 + area.x2 + 1 - TitledPage::width()) <= 1;
}

TEST(title_of_the_watch_is_in_the_middle_right_over_the_time)
{
    const TitleBarsGet get(12, 34);
    for (const Board board : { Board::Ultra, Board::UltraOnItsSide }) {
        const OnBoard on(board);
        TitledPage page;
        EXPECT_TRUE(is_in_the_middle(page.title()));
        EXPECT_TRUE(is_in_the_middle(page.time()));
        EXPECT_EQ(TitledPage::place(page.title()).y2 + 1, TitledPage::place(page.time()).y1);
        EXPECT_EQ(TitledPage::place(page.time()).y2, 78 - 4 - 1);
        EXPECT_EQ(lv_obj_get_height(page.bar), 78);
        EXPECT_EQ(TitledPage::place(page.line).y1, 78);
        EXPECT_EQ(ui_title_bar_height(), 79);
    }
}

TEST(title_on_a_small_screen_is_in_the_middle_and_has_no_time_below_it)
{
    for (const Board board : { Board::S3, Board::Pager }) {
        const OnBoard on(board);
        TitledPage page;
        EXPECT_TRUE(is_in_the_middle(page.title()));
        EXPECT_EQ(lv_obj_get_child_count(page.bar), 2u);
        EXPECT_EQ(lv_obj_get_height(page.bar), 32);
        EXPECT_EQ(ui_title_bar_height(), 33);
    }
}

TEST(title_too_long_for_the_watch_ends_in_dots_before_the_round_corners)
{
    const TitleBarsGet get(23, 59);
    TitledPage page("A title that is much too long for one line of the watch");
    EXPECT_TRUE(ends_in_dots(page.title()));
    EXPECT_EQ(lv_obj_get_height(page.title()), lv_font_get_line_height(ui_title_font()));
    EXPECT_TRUE(TitledPage::place(page.title()).x1 >= 80);
    EXPECT_TRUE(TitledPage::place(page.title()).x2 < page.width() - 80);
}

TEST(time_has_two_digits_each_and_goes_on_every_second)
{
    const TitleBarsGet get(7, 5);
    TitledPage page;
    EXPECT_EQ(std::string(lv_label_get_text(page.time())), "07:05");
    TitleBarsGet::set_time(7, 6);
    page.screen.run(1100);
    EXPECT_EQ(std::string(lv_label_get_text(page.time())), "07:06");
}

TEST(time_stops_when_its_page_is_deleted)
{
    ScriptedScreen::get();
    const int before = timers();
    {
        TitledPage page;
        EXPECT_EQ(timers(), before + 1);
    }
    EXPECT_EQ(timers(), before);
}

TEST(fonts_of_the_title_bar_are_those_of_the_board)
{
    for (const Board board : ALL_BOARDS) {
        const OnBoard on(board);
        TitledPage page;
        EXPECT_TRUE(lv_obj_get_style_text_font(page.title(), LV_PART_MAIN) == ui_title_font());
        EXPECT_TRUE(lv_obj_get_style_text_font(lv_obj_get_child(page.back(), 0), LV_PART_MAIN) == ui_back_arrow_font());
        if (page.time()) EXPECT_TRUE(lv_obj_get_style_text_font(page.time(), LV_PART_MAIN) == ui_title_time_font());
    }
}

TEST(back_button_is_a_circle_at_the_left_and_tells_the_page)
{
    static int s_times;
    s_times = 0;
    const OnBoard on(Board::Pager);         /* with touch it is hidden */
    TitledPage page("Title", [](lv_event_t *) { s_times++; });
    const lv_area_t back = TitledPage::place(page.back());
    EXPECT_EQ(back.x1, 8);
    EXPECT_EQ(lv_area_get_width(&back), 28);
    EXPECT_EQ(lv_area_get_height(&back), 28);
    page.screen.press(page.screen.finger, back.x1 + 14, back.y1 + 14);
    page.screen.lift(page.screen.finger);
    EXPECT_EQ(s_times, 1);
}
#endif /* LVGL_HOST_TEST */
