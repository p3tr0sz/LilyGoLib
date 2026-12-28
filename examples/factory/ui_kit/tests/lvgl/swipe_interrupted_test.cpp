#if defined(LVGL_HOST_TEST)
/**
 * @file  swipe_interrupted_test.cpp
 * @brief A back swipe in the middle of which something else happens: another finger, or the page, its back button or the
 *        press goes.
 */
#include "swiped_page.h"
#include "tools/host_test.h"

#include <memory>

namespace {

/* As the pointer of the desktop beside the finger. It has to be there before the page. */
class OtherFinger {
public:
    OtherFinger()
    {
        ScriptedScreen::get();
        input.device = lv_indev_create();
        lv_indev_set_type(input.device, LV_INDEV_TYPE_POINTER);
        lv_indev_set_user_data(input.device, &input);
        lv_indev_set_read_cb(input.device, [](lv_indev_t *device, lv_indev_data_t *data) {
            const ScriptedInput &from = *static_cast<ScriptedInput *>(lv_indev_get_user_data(device));
            data->point = from.point;
            data->state = from.down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
        });
    }
    ~OtherFinger() { lv_indev_delete(input.device); }
    OtherFinger(const OtherFinger &) = delete;
    OtherFinger &operator=(const OtherFinger &) = delete;

    ScriptedInput input{};
};

}   // namespace

TEST(swipe_is_felt_each_time)
{
    SwipedPage page;
    page.swipe(200, 150);
    page.swipe(200, 150);
    EXPECT_EQ(page.felt(), 2);
}

TEST(second_finger_ends_the_first_swipe_and_takes_the_page_over)
{
    OtherFinger other;
    Swiping page(60);
    page.screen.press(other.input, 100, 250);
    page.let_go();
    EXPECT_EQ(page.times_back, 0);
    EXPECT_TRUE(ui_swipe_back_is_moving(page.button));
    page.screen.slide(other.input, 150, 0, 100);
    page.screen.lift(other.input);
    page.screen.run(300);
    EXPECT_EQ(page.times_back, 1);
    EXPECT_EQ(page.x(), 0);
}

TEST(second_finger_leaves_the_first_its_long_press)
{
    OtherFinger other;
    Swiping page(60);
    page.screen.press(other.input, 100, 250);
    page.let_go();
    page.screen.lift(other.input);
    page.screen.run(300);
    int long_presses = 0;
    count(page.button, LV_EVENT_LONG_PRESSED, long_presses);
    page.screen.press(page.screen.finger, 200, 250);
    page.screen.run(450);
    page.screen.lift(page.screen.finger);
    EXPECT_EQ(long_presses, 1);
}

/* The arrow goes at once, while the finger is still down. */
TEST(swipe_on_a_small_screen_ends_when_its_page_is_hidden)
{
    const OnBoard s3(Board::S3);
    Swiping page(60, 0, 5);
    const uint32_t with_arrow = lv_obj_get_child_count(lv_layer_top());
    lv_obj_add_flag(page.root, LV_OBJ_FLAG_HIDDEN);
    page.screen.run(250);
    EXPECT_EQ(lv_obj_get_child_count(lv_layer_top()), with_arrow - 1);
    lv_obj_remove_flag(page.root, LV_OBJ_FLAG_HIDDEN);
    page.let_go();
    EXPECT_EQ(page.times_back, 0);
}

TEST(page_whose_back_button_is_deleted_during_the_swipe_or_the_slide_comes_back)
{
    for (const bool while_it_slides_out : { false, true }) {
        Swiping page(150);
        if (while_it_slides_out) page.let_go(60);
        lv_obj_delete(page.back);
        page.let_go(400);
        EXPECT_EQ(page.times_back, 0);
        EXPECT_EQ(page.x(), 0);
    }
}

/* As a message that opens does. */
TEST(page_slides_back_when_the_finger_is_reset)
{
    Swiping page(60);
    lv_indev_reset(page.screen.finger.device, nullptr);
    EXPECT_FALSE(ui_swipe_back_is_moving(page.button));
    page.screen.run(300);
    EXPECT_EQ(page.x(), 0);
    page.let_go();
    EXPECT_EQ(page.times_back, 0);
}

/* The release comes before the swipe looks at the finger again. */
TEST(swipe_does_not_go_back_when_its_page_or_its_time_went_right_before_the_release)
{
    const OnBoard s3(Board::S3);
    for (const bool page_was_hidden : { true, false }) {
        Swiping page(60, 0, 5);
        if (page_was_hidden) lv_obj_add_flag(page.root, LV_OBJ_FLAG_HIDDEN);
        else page.screen.stall(1100);
        page.screen.finger.down = false;
        lv_indev_read(page.screen.finger.device);
        page.screen.run(300);
        EXPECT_EQ(page.times_back, 0);
    }
}

TEST(page_slides_back_when_the_finger_itself_goes)
{
    auto other = std::make_unique<OtherFinger>();
    SwipedPage page;
    page.screen.press(other->input, 100, 250);
    page.screen.slide(other->input, 60, 0, 100);
    page.screen.run(40);
    EXPECT_TRUE(ui_swipe_back_is_moving(page.button));
    other.reset();
    page.screen.run(300);
    EXPECT_FALSE(ui_swipe_back_is_moving(page.button));
    EXPECT_EQ(page.x(), 0);
    EXPECT_EQ(page.times_back, 0);
}
#endif /* LVGL_HOST_TEST */
