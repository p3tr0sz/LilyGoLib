#if defined(LVGL_HOST_TEST)
/**
 * @file  encoder_on_page_test.cpp
 * @brief The page worked with an encoder: the focus stays on the button while its verb changes, is never on what is hidden, and
 *        comes back to the button of a mount when that had no success.
 */
#include "open_sd_card.h"
#include "tools/host_test.h"

using namespace sd_card;

namespace {

/* As a person does it: on until the wheel is at this button. */
bool turn_to(OpenPage &app, const char *verb)
{
    for (int i = 0; i < 12 && app.focused() != app.button(verb); i++) app.turn(1);
    return app.focused() == app.button(verb);
}

}   // namespace

TEST(sd_card_page_gives_the_encoder_back_to_the_button_of_a_mount_that_failed)
{
    OpenOnPager open(a_dead_card());
    EXPECT_TRUE(turn_to(open.app, "Mount card"));
    lv_obj_t *const button = open.app.focused();
    for (size_t mounts = 1; mounts <= 2; mounts++) {
        open.app.press_encoder();
        EXPECT_TRUE(open.app.value("Card").find("Mounting") == 0);
        EXPECT_TRUE(open.app.focused() == open.app.row("Card"));
        open.app.press_encoder();                           /* does nothing there, and the button is not to be reached */
        open.app.screen.encoder.turned = 1;
        open.app.run(20);
        EXPECT_TRUE(open.app.value("Card").find("Mounting") == 0);
        EXPECT_TRUE(open.app.focused() == open.app.row("Card"));
        open.app.run(ENOUGH_MS);
        EXPECT_EQ(open.app.value("Card"), "Mount failed");
        EXPECT_TRUE(open.app.focused() == button);
        EXPECT_TRUE(open.app.is_in_view(button));
        EXPECT_EQ(open.card.tries.size(), 4 * mounts);
    }
    lv_group_focus_obj(open.app.row("Card"));               /* once, and not each time a person turns away */
    open.app.run(3 * LOOK_MS);
    EXPECT_TRUE(open.app.focused() == open.app.row("Card"));
}

TEST(sd_card_page_leaves_the_encoder_where_the_person_turned_it_during_a_mount_that_failed)
{
    OpenOnPager open(a_dead_card());
    int times_back = 0;
    lv_obj_t *const back = lv_button_create(open.app.whole_page());     /* as the title bar has one */
    lv_obj_add_event_cb(back, [](lv_event_t *event) { ++*static_cast<int *>(lv_event_get_user_data(event)); }, LV_EVENT_CLICKED,
                        &times_back);
    EXPECT_TRUE(turn_to(open.app, "Mount card"));
    open.app.press_encoder();
    open.app.screen.encoder.turned = 1;
    open.app.run(20);
    EXPECT_TRUE(open.app.focused() == back);
    EXPECT_TRUE(open.app.value("Card").find("Mounting") == 0);
    open.app.run(ENOUGH_MS);
    EXPECT_EQ(open.app.value("Card"), "Mount failed");
    EXPECT_TRUE(open.app.focused() == back);
    open.app.press_encoder();
    open.app.run(ENOUGH_MS);
    EXPECT_EQ(times_back, 1);
    EXPECT_EQ(open.card.tries.size(), 4u);                  /* the press began no second mount */
}

TEST(sd_card_page_puts_the_encoder_on_the_state_when_the_card_is_mounted)
{
    OpenOnPager open;
    EXPECT_TRUE(turn_to(open.app, "Mount card"));
    open.app.press_encoder();
    open.app.run(LOOK_MS);
    EXPECT_EQ(open.app.value("Card"), "Mounted");
    EXPECT_TRUE(open.app.focused() == open.app.row("Card"));
    EXPECT_EQ(lv_obj_get_scroll_y(open.app.page()), 0);
    EXPECT_TRUE(turn_to(open.app, "Test speed"));
    EXPECT_TRUE(open.app.is_in_view(open.app.focused()));
}

TEST(sd_card_page_keeps_the_encoder_on_the_button_of_a_test_when_the_results_come)
{
    OpenOnPager open(a_mounted_card());
    open.app.run(100);
    EXPECT_TRUE(turn_to(open.app, "Test speed"));
    lv_obj_t *const button = open.app.focused();
    for (int i = 0; i < 2; i++) {
        open.app.press_encoder();
        EXPECT_TRUE(open.app.shows("Stop"));
        EXPECT_TRUE(open.app.focused() == button);
        open.app.run(ENOUGH_MS);
        EXPECT_EQ(open.app.value("Status"), "Done");
        EXPECT_TRUE(open.app.focused() == button);
        EXPECT_TRUE(open.app.is_in_view(button));           /* the results above it pushed it down */
        EXPECT_TRUE(open.app.is_in_view(open.app.row("Write")));
    }
}

TEST(sd_card_page_takes_the_encoder_from_what_is_gone)
{
    for (const char *const title : { "Size", "Bus speed", "Status" }) {
        OpenOnPager open(a_mounted_card());
        open.app.run(100);
        lv_group_focus_obj(open.app.row(title));
        open.card.is_in = false;
        open.app.run(LOOK_MS);
        EXPECT_TRUE(open.app.focused() == open.app.row("Card"));
    }
    OpenOnPager open(a_mounted_card());
    open.app.run(100);
    EXPECT_TRUE(turn_to(open.app, "Test speed"));
    open.card.mounted_hz = 0;                               /* unmounted from the desktop */
    open.app.run(LOOK_MS);
    EXPECT_TRUE(open.app.focused() == open.app.row("Card"));
    EXPECT_TRUE(turn_to(open.app, "Mount card"));
}

TEST(sd_card_page_leaves_the_encoder_where_it_is_while_nothing_changes)
{
    OpenOnPager open(a_mounted_card());
    open.app.run(100);
    for (const char *const title : { "Card", "Format", "Status" }) {
        lv_group_focus_obj(open.app.row(title));
        open.app.run(400);
        const int32_t place = lv_obj_get_scroll_y(open.app.page());
        open.app.run(3 * LOOK_MS);
        EXPECT_TRUE(open.app.focused() == open.app.row(title));
        EXPECT_EQ(lv_obj_get_scroll_y(open.app.page()), place);
    }
    OpenOnPager unmounted;                                  /* no mount has taken it from the button */
    lv_group_focus_obj(unmounted.app.row("Card"));
    unmounted.app.run(3 * LOOK_MS);
    EXPECT_TRUE(unmounted.app.focused() == unmounted.app.row("Card"));
}
#endif /* LVGL_HOST_TEST */
