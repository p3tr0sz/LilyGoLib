#if defined(LVGL_HOST_TEST)
/**
 * @file  page_move_test.cpp
 * @brief Who shows what lies under a page hears when a finger moves the page aside, and when it covers that again.
 */
#include "swiped_page.h"
#include "tools/host_test.h"
#include "ui_kit/page_move.h"

#include <string>

namespace {

std::string s_heard;
bool s_stays = false;

/* The parent of the page writes down what it hears. */
struct Under {
    Under()
    {
        s_heard.clear();
        lv_obj_add_event_cb(parent, [](lv_event_t *) { s_heard += "leaves "; }, ui_page_leaves_place_event(), nullptr);
        lv_obj_add_event_cb(parent, [](lv_event_t *) { s_heard += "in place "; }, ui_page_is_in_place_event(), nullptr);
    }
    ~Under() { lv_obj_delete(parent); }
    lv_obj_t *const parent = SwipedPage::full_size(lv_screen_active());
};

void finger_goes(SwipedPage &page, int32_t dx)
{
    page.screen.press(page.screen.finger, 100, SwipedPage::height() / 2);
    page.screen.slide(page.screen.finger, dx, 0, 100);
    page.screen.run(40);
}

void finger_lets_go(SwipedPage &page)
{
    page.screen.finger.down = false;
    page.screen.run(300);
}

}   // namespace

TEST(page_that_slides_back_says_so_when_it_is_there)
{
    Under under;
    {
        SwipedPage page(under.parent);
        finger_goes(page, 60);
        EXPECT_EQ(s_heard, "leaves ");
        finger_lets_go(page);
        EXPECT_EQ(s_heard, "leaves in place ");
    }
}

TEST(page_that_is_deleted_once_it_is_out_says_nothing_more)
{
    Under under;
    {
        SwipedPage page(under.parent);
        page.goes_when_asked = true;
        finger_goes(page, 150);
        finger_lets_go(page);
        EXPECT_TRUE(page.root == nullptr);
        EXPECT_EQ(s_heard, "leaves ");
    }
}

TEST(page_that_stays_after_it_was_out_says_that_it_is_back)
{
    Under under;
    {
        SwipedPage page(under.parent);
        finger_goes(page, 150);
        finger_lets_go(page);
        EXPECT_EQ(page.times_back, 1);
        EXPECT_EQ(s_heard, "leaves in place ");
    }
}

TEST(page_under_a_tap_or_a_swipe_to_the_left_says_nothing)
{
    Under under;
    {
        SwipedPage page(under.parent);
        page.swipe(200, 0);
        page.swipe(200, -120);
        EXPECT_EQ(s_heard, "");
    }
}

TEST(page_is_asked_each_time_whether_back_stays_in_the_app)
{
    lv_obj_t *const content = ui_create_app_page(lv_screen_active(), "Page", [](lv_event_t *) {});
    lv_obj_t *const page = static_cast<lv_obj_t *>(lv_obj_get_user_data(content));
    EXPECT_FALSE(ui_does_back_stay_in_app(page));
    s_stays = true;
    ui_back_stays_in_app_when(content, [] { return s_stays; });
    EXPECT_TRUE(ui_does_back_stay_in_app(page));
    s_stays = false;
    EXPECT_FALSE(ui_does_back_stay_in_app(page));
    ui_destroy_app_page(content);
    ui_back_stays_in_app_when(nullptr, [] { return true; });
}
#endif /* LVGL_HOST_TEST */
