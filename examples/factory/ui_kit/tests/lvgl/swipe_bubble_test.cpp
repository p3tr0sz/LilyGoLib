#if defined(LVGL_HOST_TEST)
/**
 * @file  swipe_bubble_test.cpp
 * @brief The round arrow of a small screen: from which edge it comes, how far, and that it goes again.
 */
#include "label_text.h"
#include "swiped_page.h"
#include "tools/host_test.h"

namespace {

/* A finger on an S3 that has gone inward from an edge. */
struct FromEdge {
    const OnBoard s3{ Board::S3 };
    SwipedPage page;

    FromEdge(int32_t x, int32_t dx, int32_t y = 120)
    {
        page.screen.press(page.screen.finger, x, y);
        page.screen.slide(page.screen.finger, dx, 0, 100);
        page.screen.run(40);
    }
    static lv_obj_t *bubble() { return lv_obj_get_child(lv_layer_top(), -1); }
    static lv_area_t area()
    {
        lv_area_t area;
        lv_obj_update_layout(bubble());
        lv_obj_get_coords(bubble(), &area);
        return area;
    }
    static std::string arrow() { return lv_label_get_text(lv_obj_get_child(bubble(), 0)); }
};

uint32_t bubbles() { return lv_obj_get_child_count(lv_layer_top()); }

}   // namespace

TEST(bubble_comes_in_from_the_edge_of_the_swipe_with_an_arrow_out_of_the_screen)
{
    ScriptedScreen::get().run(3000);        /* the toast of the last test */
    {
        const FromEdge left(5, 48);
        EXPECT_EQ(left.arrow(), LV_SYMBOL_LEFT);
        EXPECT_EQ(left.area().x1, 88 / 3 - 88);
        EXPECT_EQ(left.area().x2 + 1, 88 / 3);
    }
    const FromEdge right(235, -48);
    EXPECT_EQ(right.arrow(), LV_SYMBOL_RIGHT);
    EXPECT_EQ(right.area().x1, 240 - 88 / 3);
}

TEST(bubble_shows_only_once_the_swipe_has_begun_and_bright_when_it_is_far_enough)
{
    FromEdge edge(5, 9);
    EXPECT_FALSE(lv_obj_is_visible(edge.bubble()));
    edge.page.screen.slide(edge.page.screen.finger, 20, 0, 50);
    edge.page.screen.run(40);
    EXPECT_TRUE(lv_obj_is_visible(edge.bubble()));
    EXPECT_TRUE(lv_color_eq(lv_obj_get_style_bg_color(edge.bubble(), LV_PART_MAIN), UI_COLOR_ACCENT_DIM));
    edge.page.screen.slide(edge.page.screen.finger, 30, 0, 50);
    edge.page.screen.run(40);
    EXPECT_TRUE(lv_color_eq(lv_obj_get_style_bg_color(edge.bubble(), LV_PART_MAIN), UI_COLOR_ACCENT));
}

TEST(bubble_goes_with_the_finger_up_and_down_but_stays_on_the_screen)
{
    {
        const FromEdge middle(5, 48, 120);
        EXPECT_EQ(middle.area().y1, 120 - 44);
    }
    {
        const FromEdge top(5, 48, 2);
        EXPECT_EQ(top.area().y1, 8);
    }
    const FromEdge bottom(5, 48, 238);
    EXPECT_EQ(bottom.area().y2, 239 - 8);
}

TEST(bubble_fades_when_the_finger_goes_however_that_ends)
{
    const uint32_t before = bubbles();
    for (const int32_t dx : { 30, 60 }) {
        FromEdge edge(5, dx);
        EXPECT_EQ(bubbles(), before + 1);
        edge.page.screen.finger.down = false;
        edge.page.screen.run(60);
        EXPECT_EQ(bubbles(), before + 1);
        edge.page.screen.run(200);
        EXPECT_EQ(bubbles(), before);
        EXPECT_EQ(edge.page.times_back, dx == 60 ? 1 : 0);
    }
    FromEdge edge(5, 30);
    lv_obj_delete(edge.page.root);
    edge.page.root = nullptr;
    EXPECT_EQ(bubbles(), before);
}

TEST(bubble_is_not_for_the_watch)
{
    const uint32_t before = bubbles();
    SwipedPage page;
    page.screen.press(page.screen.finger, 5, 250);
    page.screen.slide(page.screen.finger, 60, 0, 100);
    EXPECT_EQ(bubbles(), before);
}
#endif /* LVGL_HOST_TEST */
