#if defined(LVGL_HOST_TEST)
/**
 * @file  leaving_question_covered_test.cpp
 * @brief The question before the watch ends when something comes over it or the display goes dark: it is gone, as with
 *        "Cancel", so that a second tap on what lay over it cannot end the watch.
 */
#include "scripted_power.h"

#include "shell/dark_cover.h"
#include "ui_kit/message_view.h"
#include "ui_kit/toast.h"

namespace {

constexpr uint32_t AT_ONCE_MS = 15;

struct Covered : WatchToLeave {
    Covered()
    {
        leave(Leaving::PowerOff);
        lv_obj_update_layout(lv_layer_top());
        lv_area_t area;
        lv_obj_get_coords(button_of("Power off anyway"), &area);
        anyway = { (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2 };
        messages_before = ui_messages_shown();
    }
    bool is_asking() const { return shown().find("Power off now?") != std::string::npos; }
    void tap_at(lv_point_t place)
    {
        screen.press(screen.finger, place.x, place.y);
        screen.lift(screen.finger);
    }
    void expect_cancelled()
    {
        EXPECT_FALSE(is_asking());
        EXPECT_TRUE(display_may_go_dark());
        EXPECT_EQ(story(), "");
        EXPECT_EQ(ui_messages_shown(), messages_before);        /* one more would light a dark display */
    }

    WorkInProgress recording{ RunningWork::Recording };
    lv_point_t anyway{};
    uint32_t messages_before = 0;
};

/* Over the whole display, as a ringing alarm or the low battery. A tap anywhere is its "Stop". */
lv_obj_t *cover(lv_obj_t *layer)
{
    lv_obj_t *const page = lv_obj_create(layer);
    lv_obj_remove_style_all(page);
    lv_obj_set_size(page, LV_PCT(100), LV_PCT(100));
    lv_obj_add_event_cb(page, [](lv_event_t *event) { lv_obj_delete(lv_event_get_current_target_obj(event)); }, LV_EVENT_CLICKED, nullptr);
    return page;
}

}   // namespace

TEST(leaving_question_is_cancelled_as_soon_as_something_lies_over_it)
{
    for (lv_obj_t *const layer : { lv_layer_top(), lv_layer_sys() }) {
        Covered watch;
        const OwnedObject page(cover(layer));
        watch.screen.run(AT_ONCE_MS);
        watch.expect_cancelled();
        const WorkInProgress update(RunningWork::Update);
        watch.screen.run(5000);
        watch.expect_cancelled();
        EXPECT_TRUE(lv_obj_get_child(layer, -1) == page.get());
    }
}

TEST(leaving_question_is_cancelled_when_the_display_goes_dark)
{
    Covered watch;
    DarkCover dark;
    dark.show();
    watch.screen.run(AT_ONCE_MS);
    watch.expect_cancelled();
    dark.hide();
    watch.tap_at(watch.anyway);
    watch.screen.run(1000);
    watch.expect_cancelled();
}

/* "Stop" of an alarm and "Not now" of the low battery lie exactly over "Power off anyway". */
TEST(leaving_question_does_not_hear_a_second_tap_on_what_lay_over_it_however_late)
{
    for (const uint32_t between_ms : { 0, 100, 300, 600, 1000 }) {
        Covered watch;
        cover(lv_layer_top());
        watch.screen.run(3000);
        watch.tap_at(watch.anyway);
        watch.screen.run(between_ms);
        watch.tap_at(watch.anyway);
        watch.screen.run(1000);
        watch.expect_cancelled();
        EXPECT_EQ(watch.shown(), "");
    }
}

/* A slow card holds the UI up right when the alarm rings, and the finger is there before the next look. */
TEST(leaving_question_is_cancelled_before_a_finger_reaches_what_has_come_over_it)
{
    Covered watch;
    cover(lv_layer_top());
    watch.screen.stall(2000);
    watch.tap_at(watch.anyway);
    watch.screen.stall(2000);
    watch.tap_at(watch.anyway);
    watch.screen.run(1000);
    watch.expect_cancelled();
}

TEST(leaving_question_does_not_hear_a_finger_that_was_on_its_button_when_something_came_over_it)
{
    Covered watch;
    watch.screen.press(watch.screen.finger, watch.anyway.x, watch.anyway.y);
    const OwnedObject page(cover(lv_layer_top()));
    watch.screen.run(AT_ONCE_MS);
    watch.screen.lift(watch.screen.finger);
    watch.screen.run(1000);
    watch.expect_cancelled();
}

TEST(leaving_question_under_another_message_leaves_the_encoder_and_the_keys_to_that)
{
    Covered watch;
    MessageBox other;
    other.open("Offline", "Connect to Wi-Fi first", { "OK" });
    watch.messages_before++;
    watch.screen.run(1000);
    watch.expect_cancelled();
    EXPECT_TRUE(other.is_open());
    watch.press_enter();
    EXPECT_FALSE(other.is_open());
    EXPECT_TRUE(watch.is_the_encoder_here());
    watch.expect_cancelled();
}

TEST(leaving_question_stays_under_a_toast)
{
    Covered watch;
    ui_toast("Saved");
    watch.screen.run(500);
    EXPECT_TRUE(watch.is_asking());
    watch.answer("Power off anyway");
    EXPECT_EQ(watch.story(), " save 1000ms off");
}

TEST(leaving_asks_again_after_a_question_that_was_covered)
{
    Covered watch;
    const OwnedObject page(cover(lv_layer_sys()));
    watch.screen.run(AT_ONCE_MS);
    lv_obj_add_flag(page.get(), LV_OBJ_FLAG_HIDDEN);
    watch.leave(Leaving::PowerOff);
    EXPECT_TRUE(watch.is_asking());
    watch.answer("Power off anyway");
    EXPECT_EQ(watch.story(), " save 1000ms off");
}

#endif /* LVGL_HOST_TEST */
