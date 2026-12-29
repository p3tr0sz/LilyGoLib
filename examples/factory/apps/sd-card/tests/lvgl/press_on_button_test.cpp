#if defined(LVGL_HOST_TEST)
/**
 * @file  press_on_button_test.cpp
 * @brief A press on a button whose verb changes under the finger counts only for what the button said when it began.
 */
#include "open_sd_card.h"
#include "tools/host_test.h"

using namespace sd_card;

/* The last block of a test is read while the finger comes down, so LVGL hears of it only when the test has ended. */
static void put_finger_down_at_the_end(OpenSdCard &open, const lv_point_t &place)
{
    open.card.file.before_a_read = [&open, place](int reads) {
        if (reads < static_cast<int>(SpeedTest::BLOCKS) - 1) return;
        open.app.screen.finger.point = place;
        open.app.screen.finger.down = true;
        open.app.screen.stall(30);
    };
}

TEST(sd_card_page_begins_no_test_when_a_finger_on_stop_is_lifted_after_the_end)
{
    OpenMounted open;
    open.app.run(100);
    open.app.tap("Test speed");
    open.app.press("Stop");
    open.app.run(ENOUGH_MS);
    EXPECT_EQ(open.app.value("Status"), "Done");
    const int writes = open.card.file.writes;
    open.app.screen.lift(open.app.screen.finger);
    open.app.run(ENOUGH_MS);
    EXPECT_EQ(open.card.file.writes, writes);
    EXPECT_EQ(open.app.value("Status"), "Done");
    open.app.tap("Test speed");                             /* the next press counts again */
    EXPECT_EQ(open.app.value("Status"), "Testing...");
}

TEST(sd_card_page_begins_no_test_when_the_encoder_on_stop_is_let_go_after_the_end)
{
    OpenOnPager open(a_mounted_card());
    open.app.run(100);
    lv_group_focus_obj(open.app.button("Test speed"));
    open.app.press_encoder();
    EXPECT_TRUE(open.app.shows("Stop"));
    open.app.screen.press(open.app.screen.encoder);
    open.app.run(ENOUGH_MS);
    const int writes = open.card.file.writes;
    open.app.screen.lift(open.app.screen.encoder);
    open.app.run(ENOUGH_MS);
    EXPECT_EQ(open.card.file.writes, writes);
    EXPECT_EQ(open.app.value("Status"), "Done");
}

TEST(sd_card_page_takes_a_finger_that_came_down_in_the_last_step_of_a_test_for_one_on_stop)
{
    OpenMounted open;
    open.app.run(100);
    open.app.tap("Test speed");
    put_finger_down_at_the_end(open, open.app.place_of("Stop"));
    open.app.run(ENOUGH_MS);
    EXPECT_EQ(open.app.value("Status"), "Done");
    const int writes = open.card.file.writes;
    open.app.screen.lift(open.app.screen.finger);
    open.app.run(ENOUGH_MS);
    EXPECT_EQ(open.card.file.writes, writes);
}

/* The test has ended then, but the page still says "Stop" when LVGL hears of it. */
static void let_go_in_the_last_step(OpenSdCard &open, ScriptedInput &input)
{
    open.card.file.before_a_read = [&open, &input](int reads) {
        if (reads < static_cast<int>(SpeedTest::BLOCKS) - 1) return;
        input.down = false;
        open.app.screen.stall(5);
    };
}

static void ends_with_one_test(OpenSdCard &open)
{
    EXPECT_TRUE(open.app.shows("Stop"));
    open.app.run(ENOUGH_MS);
    EXPECT_EQ(open.card.file.writes, static_cast<int>(SpeedTest::BLOCKS));
    EXPECT_EQ(open.app.value("Status"), "Done");
    EXPECT_TRUE(open.app.shows("Test speed"));
}

TEST(sd_card_page_begins_no_test_when_a_finger_on_stop_is_lifted_in_the_last_step)
{
    OpenMounted open;
    open.app.run(100);
    open.app.tap("Test speed");
    open.app.press("Stop");
    let_go_in_the_last_step(open, open.app.screen.finger);
    ends_with_one_test(open);
}

TEST(sd_card_page_begins_no_test_when_the_encoder_on_stop_is_let_go_in_the_last_step)
{
    OpenOnPager open(a_mounted_card());
    open.app.run(100);
    lv_group_focus_obj(open.app.button("Test speed"));
    open.app.press_encoder();
    open.app.screen.press(open.app.screen.encoder);
    let_go_in_the_last_step(open, open.app.screen.encoder);
    ends_with_one_test(open);
}

/* Each try holds the thread for 0.6 s, as the driver does with a card that does not answer, and the finger comes down in it
 * where the button was and will be again. */
TEST(sd_card_page_begins_no_mount_with_a_finger_that_came_down_during_one)
{
    for (size_t in_try = 1; in_try <= 4; in_try++) {
        OpenDead open;
        const lv_point_t place = open.app.place_of("Mount card");
        open.app.tap("Mount card");
        open.card.before_a_try = [&](uint32_t) {
            open.app.screen.stall(600);
            if (open.card.tries.size() + 1 != in_try) return;
            open.app.screen.finger.point = place;
            open.app.screen.finger.down = true;
        };
        open.app.run(ENOUGH_MS);
        open.app.screen.lift(open.app.screen.finger);
        open.app.run(ENOUGH_MS);
        EXPECT_EQ(open.card.tries.size(), 4u);
        EXPECT_EQ(open.app.value("Card"), "Mount failed");
    }
}

TEST(sd_card_page_mounts_nothing_when_somebody_else_did_so_under_the_finger)
{
    OpenSdCard open;
    open.app.press("Mount card");
    open.card.mounted_hz = 4000000;                         /* by the web server */
    open.app.run(2 * LOOK_MS);
    EXPECT_EQ(open.app.value("Card"), "Mounted");
    open.card.mounted_hz = 0;
    open.app.run(2 * LOOK_MS);
    EXPECT_TRUE(open.app.shows("Mount card"));
    open.app.screen.lift(open.app.screen.finger);
    open.app.run(ENOUGH_MS);
    EXPECT_TRUE(open.card.tries.empty());
    EXPECT_FALSE(lv_obj_has_state(open.app.button("Mount card"), LV_STATE_PRESSED));
}

/* The button cannot hear that the finger goes while it is away. */
TEST(sd_card_page_does_not_draw_a_button_as_pressed_whose_finger_went_while_it_was_away)
{
    OpenSdCard open;
    open.app.press("Mount card");
    EXPECT_TRUE(lv_obj_has_state(open.app.button("Mount card"), LV_STATE_PRESSED));
    open.card.mounted_hz = 4000000;
    open.app.run(2 * LOOK_MS);
    open.app.screen.lift(open.app.screen.finger);
    open.card.mounted_hz = 0;
    open.app.run(2 * LOOK_MS);
    EXPECT_TRUE(open.app.shows("Mount card"));
    EXPECT_FALSE(lv_obj_has_state(open.app.button("Mount card"), LV_STATE_PRESSED));
}
#endif /* LVGL_HOST_TEST */
