#if defined(LVGL_HOST_TEST)
/**
 * @file  toast_test.cpp
 * @brief ui_toast(): one message at a time that goes by itself, whatever happens to the app that sent it.
 */
#include "app_on_page.h"
#include "app_page.h"
#include "tools/host_test.h"
#include "ui_kit/sub_page.h"
#include "ui_kit/toast.h"

static constexpr uint32_t SHOWN_MS = UI_TOAST_MS;

static uint32_t toasts() { return lv_obj_get_child_count(lv_layer_top()); }
static lv_obj_t *shown(const char *text) { return find_text(lv_layer_top(), text); }

/* Until the one of the test before is gone. */
struct NoToast {
    NoToast() { ScriptedScreen::get().run(2 * SHOWN_MS); }
};

TEST(toast_is_low_on_the_screen_and_goes_by_itself)
{
    AppPage app;
    NoToast none;
    ui_toast("Saved");
    app.screen.run(100);
    lv_area_t area;
    lv_obj_get_coords(lv_obj_get_parent(shown("Saved")), &area);
    EXPECT_TRUE(area.y1 > lv_display_get_vertical_resolution(nullptr) / 2);
    EXPECT_TRUE(area.y2 < lv_display_get_vertical_resolution(nullptr));
    app.screen.run(SHOWN_MS - 200);
    EXPECT_EQ(toasts(), 1u);
    app.screen.run(200);
    EXPECT_EQ(toasts(), 0u);
}

TEST(toast_takes_the_place_of_the_last_one_and_its_time_starts_anew)
{
    AppPage app;
    NoToast none;
    ui_toast("one");
    app.screen.run(SHOWN_MS - 100);
    ui_toast("two");
    EXPECT_EQ(toasts(), 1u);
    app.screen.run(SHOWN_MS - 100);
    EXPECT_TRUE(shown("two") != nullptr);
    app.screen.run(200);
    EXPECT_EQ(toasts(), 0u);
}

TEST(toast_stays_as_long_as_it_is_told_to)
{
    AppPage app;
    NoToast none;
    ui_toast("a longer text", 4000);
    app.screen.run(3900);
    EXPECT_EQ(toasts(), 1u);
    app.screen.run(200);
    EXPECT_EQ(toasts(), 0u);
}

TEST(toast_may_say_the_text_of_the_last_one_again)
{
    AppPage app;
    NoToast none;
    ui_toast("again");
    ui_toast(lv_label_get_text(shown("again")));
    EXPECT_TRUE(shown("again") != nullptr);
    EXPECT_EQ(toasts(), 1u);
}

TEST(toast_of_an_app_that_closes_stays_for_its_time)
{
    AppPage app;
    NoToast none;
    app.close([] { ui_toast("Bye"); });             /* which runs on for 500 ms */
    EXPECT_TRUE(shown("Bye") != nullptr);
    app.screen.run(SHOWN_MS);
    EXPECT_EQ(toasts(), 0u);
}

TEST(toast_lets_a_finger_through)
{
    AppPage app;
    NoToast none;
    int taps = 0;
    lv_obj_t *below = lv_button_create(app.page());
    lv_obj_set_size(below, LV_PCT(100), LV_PCT(100));
    lv_obj_add_event_cb(below, [](lv_event_t *event) { ++*static_cast<int *>(lv_event_get_user_data(event)); }, LV_EVENT_CLICKED, &taps);
    ui_toast("Saved");
    app.screen.run(50);
    lv_area_t area;
    lv_obj_get_coords(shown("Saved"), &area);
    app.screen.press(app.screen.finger, (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2);
    app.screen.lift(app.screen.finger);
    EXPECT_EQ(taps, 1);
}

TEST(toast_without_memory_is_not_shown_and_asks_lvgl_for_nothing)
{
    AppPage app;
    NoToast none;
    const LvglShortage shortage;
    ui_toast("Saved");
    EXPECT_EQ(toasts(), 0u);
    EXPECT_EQ(shortage.refused(), 0);
}
TEST(toast_from_a_page_that_slides_away_outlives_the_app)
{
    AppPage app;
    NoToast none;
    SubPage page([] { ui_toast("left"); });
    page.open(app.button, "Title", [](lv_obj_t *content) { lv_button_create(content); });
    app.screen.run(50);
    ui_toast("one");
    page.close();
    EXPECT_EQ(toasts(), 1u);
    app.screen.run(50);
    app.close([] {});
    EXPECT_EQ(toasts(), 1u);
    app.screen.run(2 * SHOWN_MS);
    EXPECT_EQ(toasts(), 0u);
}
#endif /* LVGL_HOST_TEST */
