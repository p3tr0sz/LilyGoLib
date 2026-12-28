#if defined(LVGL_HOST_TEST)
/**
 * @file  title_bar_hiding_test.cpp
 * @brief The title bar that goes by itself: when it goes, what brings it back, and what happens when the page goes, is
 *        covered or loses a part of itself in between.
 */
#include "lvgl_memory.h"
#include "titled_page.h"
#include "tools/host_test.h"
#include "ui_kit/title_bar_hiding.h"

namespace {

constexpr uint32_t AFTER_MS = 1000;

/* Its content is higher than the screen, so that it scrolls. */
struct HidingPage : TitledPage {
    HidingPage()
    {
        tall = lv_obj_create(content);
        lv_obj_set_size(tall, LV_PCT(100), 3 * height());
        ui_app_page_enable_nav_auto_hide(content, AFTER_MS);
    }
    bool is_hidden() const { return lv_obj_has_flag(bar, LV_OBJ_FLAG_HIDDEN); }
    void wait_until_hidden() { screen.run(AFTER_MS + 50); }
    void touch(int32_t y)
    {
        screen.press(screen.finger, 200, y);
        screen.lift(screen.finger);
    }
    void scroll(int32_t dy)
    {
        screen.press(screen.finger, 200, 250);
        screen.slide(screen.finger, 0, dy, 60);
        screen.lift(screen.finger);
        screen.run(400);        /* until it has come to rest, before the bar goes again */
    }
    lv_obj_t *tall;
};

}   // namespace

TEST(content_takes_the_place_of_the_hidden_title_bar_and_gives_it_back)
{
    HidingPage page;
    page.wait_until_hidden();
    EXPECT_TRUE(page.is_hidden());
    EXPECT_TRUE(lv_obj_has_flag(page.line, LV_OBJ_FLAG_HIDDEN));
    EXPECT_EQ(TitledPage::place(page.content).y1, 0);
    EXPECT_EQ(lv_obj_get_height(page.content), page.height());
    page.touch(10);
    EXPECT_FALSE(page.is_hidden());
    EXPECT_FALSE(lv_obj_has_flag(page.line, LV_OBJ_FLAG_HIDDEN));
    EXPECT_EQ(TitledPage::place(page.content).y1, ui_title_bar_height());
    EXPECT_EQ(lv_obj_get_height(page.content), page.height() - ui_title_bar_height());
}

TEST(touch_brings_the_title_bar_back_only_at_the_top_edge)
{
    HidingPage page;
    page.wait_until_hidden();
    page.touch(29);
    EXPECT_TRUE(page.is_hidden());
    page.touch(28);
    EXPECT_FALSE(page.is_hidden());
}

TEST(scroll_lets_the_title_bar_stay_but_does_not_bring_it_back)
{
    HidingPage page;
    page.screen.press(page.screen.finger, 200, 450);
    page.screen.slide(page.screen.finger, 0, -400, 2 * AFTER_MS);
    EXPECT_FALSE(page.is_hidden());
    page.screen.lift(page.screen.finger);
    page.screen.run(2 * AFTER_MS);
    EXPECT_TRUE(page.is_hidden());
    for (const int32_t dy : { 120, -120 }) {
        page.scroll(dy);
        EXPECT_TRUE(page.is_hidden());
    }
}

/* As the brightness of the light bar app does. */
TEST(swipe_up_on_a_widget_that_keeps_its_gestures_brings_the_title_bar_back)
{
    HidingPage page;
    lv_obj_remove_flag(page.content, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(page.tall, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(page.tall, LV_OBJ_FLAG_GESTURE_BUBBLE);
    page.wait_until_hidden();
    page.scroll(120);
    EXPECT_TRUE(page.is_hidden());
    page.scroll(-120);
    EXPECT_FALSE(page.is_hidden());
}

TEST(key_brings_the_title_bar_back)
{
    HidingPage page;
    lv_obj_t *const button = lv_button_create(page.tall);
    lv_group_focus_obj(button);
    page.wait_until_hidden();
    page.screen.keyboard.key = 'a';
    page.screen.press(page.screen.keyboard);
    page.screen.lift(page.screen.keyboard);
    page.screen.keyboard.key = LV_KEY_ENTER;
    EXPECT_FALSE(page.is_hidden());
}

TEST(every_touch_lets_the_title_bar_stay_for_the_whole_time_again)
{
    HidingPage page;
    page.screen.run(AFTER_MS - 200);
    page.touch(300);
    page.screen.run(AFTER_MS - 200);
    EXPECT_FALSE(page.is_hidden());
    page.screen.run(250);
    EXPECT_TRUE(page.is_hidden());
}

/* Deep in the content, and there after the page: a card with its rows. */
TEST(widgets_made_later_pass_their_touches_on)
{
    HidingPage page;
    lv_obj_t *const card = lv_obj_create(page.content);
    lv_obj_move_to_index(card, 0);
    lv_obj_t *const button = lv_button_create(card);
    lv_obj_align(button, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_set_style_pad_all(card, 0, 0);
    lv_obj_t *const deep = lv_button_create(lv_obj_create(page.tall));
    page.wait_until_hidden();
    lv_obj_send_event(deep, LV_EVENT_KEY, nullptr);
    EXPECT_FALSE(page.is_hidden());
    page.wait_until_hidden();
    page.touch(20);
    EXPECT_FALSE(page.is_hidden());
}

/* As in Settings, where the switch for it is on the page. */
TEST(widgets_that_were_there_before_hiding_was_turned_on_pass_their_touches_on)
{
    TitledPage page;
    lv_obj_t *const deep = lv_button_create(lv_obj_create(lv_obj_create(page.content)));
    ui_app_page_enable_nav_auto_hide(page.content, AFTER_MS);
    page.screen.run(AFTER_MS + 50);
    EXPECT_TRUE(lv_obj_has_flag(page.bar, LV_OBJ_FLAG_HIDDEN));
    lv_obj_send_event(deep, LV_EVENT_KEY, nullptr);
    EXPECT_FALSE(lv_obj_has_flag(page.bar, LV_OBJ_FLAG_HIDDEN));
}

TEST(title_bar_stays_after_hiding_was_turned_off)
{
    HidingPage page;
    page.wait_until_hidden();
    ui_app_page_disable_nav_auto_hide(page.content);
    EXPECT_FALSE(page.is_hidden());
    page.screen.run(2 * AFTER_MS);
    page.touch(300);
    page.screen.run(2 * AFTER_MS);
    EXPECT_FALSE(page.is_hidden());
}

TEST(hiding_turned_on_again_takes_the_new_time)
{
    HidingPage page;
    const int before = timers();
    ui_app_page_disable_nav_auto_hide(page.content);
    ui_app_page_enable_nav_auto_hide(page.content, 2 * AFTER_MS);
    page.screen.run(AFTER_MS + 100);
    EXPECT_FALSE(page.is_hidden());
    page.screen.run(AFTER_MS);
    EXPECT_TRUE(page.is_hidden());
    EXPECT_EQ(timers(), before);
}

TEST(hiding_turned_on_while_it_is_on_begins_its_time_anew)
{
    HidingPage page;
    page.screen.run(AFTER_MS - 200);
    ui_app_page_enable_nav_auto_hide(page.content, AFTER_MS);
    page.screen.run(AFTER_MS - 200);
    EXPECT_FALSE(page.is_hidden());
    page.screen.run(250);
    EXPECT_TRUE(page.is_hidden());
}

TEST(only_a_page_with_a_title_bar_hides_it)
{
    ScriptedScreen::get();
    lv_obj_t *const bare = ui_create_bare_page(lv_screen_active(), nullptr);
    lv_obj_t *const loose = lv_obj_create(bare);
    const int before = timers();
    for (lv_obj_t *const none : { static_cast<lv_obj_t *>(nullptr), loose, bare }) {
        ui_app_page_disable_nav_auto_hide(none);
        ui_app_page_enable_nav_auto_hide(none, AFTER_MS);
    }
    EXPECT_EQ(timers(), before);
    ui_destroy_app_page(bare);
}

/* ── Something else happens in between ── */

TEST(page_deleted_with_its_title_bar_shown_or_hidden_leaves_nothing)
{
    ScriptedScreen::get();
    const int before = timers();
    for (const uint32_t after_ms : { 0u, AFTER_MS - 100, AFTER_MS + 50 }) {
        const size_t held = lvgl_blocks();
        HidingPage page;
        page.screen.run(after_ms);
        page.close();
        EXPECT_EQ(timers(), before);
        page.screen.run(2 * AFTER_MS);
        EXPECT_EQ(lvgl_blocks(), held);
    }
}

TEST(page_deleted_under_the_finger_that_brings_the_title_bar_back)
{
    ScriptedScreen::get();
    const int before = timers();
    HidingPage page;
    page.wait_until_hidden();
    page.screen.press(page.screen.finger, 200, 10);
    EXPECT_FALSE(page.is_hidden());
    page.close();
    page.screen.slide(page.screen.finger, 0, 100, 100);
    page.screen.lift(page.screen.finger);
    EXPECT_EQ(timers(), before);
}

/* The page goes while LVGL still tells of the touch: the widget hears it before the content. */
TEST(page_deleted_by_the_widget_that_is_touched)
{
    ScriptedScreen::get();
    const int before = timers();
    HidingPage page;
    page.wait_until_hidden();
    lv_obj_add_event_cb(page.tall, [](lv_event_t *event) { lv_obj_delete(static_cast<lv_obj_t *>(lv_event_get_user_data(event))); },
                        LV_EVENT_PRESSED, page.page);
    page.touch(10);
    EXPECT_FALSE(ui_exists(page.page));
    EXPECT_EQ(timers(), before);
}

/* An app that lets go of its page may still turn the hiding on or off: from a widget, or from the page itself. */
TEST(hiding_turned_on_or_off_while_its_page_is_being_deleted_does_nothing)
{
    ScriptedScreen::get();
    const int before = timers();
    const lv_event_cb_t turn_off = [](lv_event_t *event) { ui_app_page_disable_nav_auto_hide(static_cast<lv_obj_t *>(lv_event_get_user_data(event))); };
    const lv_event_cb_t turn_on = [](lv_event_t *event) { ui_app_page_enable_nav_auto_hide(static_cast<lv_obj_t *>(lv_event_get_user_data(event)), AFTER_MS); };
    for (const lv_event_cb_t turn : { turn_off, turn_on }) {
        for (const bool by_the_page : { false, true }) {
            HidingPage page;
            page.wait_until_hidden();
            lv_obj_add_event_cb(by_the_page ? page.page : page.tall, turn, LV_EVENT_DELETE, page.content);
            page.close();
            EXPECT_EQ(timers(), before);
        }
    }
}

/* The bar and the line go before the content, which may scroll then: LVGL looks for another widget to focus. */
TEST(content_that_scrolls_while_its_page_is_being_deleted_starts_nothing)
{
    ScriptedScreen::get();
    const int before = timers();
    for (const bool bar_went_first : { false, true }) {
        HidingPage page;
        if (bar_went_first) lv_obj_delete(page.bar);
        lv_obj_add_event_cb(page.line, [](lv_event_t *event) {
            lv_obj_send_event(static_cast<lv_obj_t *>(lv_event_get_user_data(event)), LV_EVENT_SCROLL, nullptr);
        }, LV_EVENT_DELETE, page.content);
        page.close();
        EXPECT_EQ(timers(), before);
    }
}

TEST(title_bar_goes_and_comes_on_a_page_that_is_hidden_or_covered)
{
    HidingPage page;
    lv_obj_add_flag(page.page, LV_OBJ_FLAG_HIDDEN);
    page.wait_until_hidden();
    EXPECT_TRUE(page.is_hidden());
    lv_obj_remove_flag(page.page, LV_OBJ_FLAG_HIDDEN);
    page.touch(10);
    EXPECT_FALSE(page.is_hidden());

    lv_obj_t *const over = ui_push_page(page.content, "Over it");
    page.screen.run(AFTER_MS);
    EXPECT_TRUE(page.is_hidden());
    page.touch(10);                                     /* the page over it takes that */
    EXPECT_TRUE(page.is_hidden());
    ui_pop_page(over);
    page.screen.run(400);
    page.touch(10);
    EXPECT_FALSE(page.is_hidden());
}

TEST(page_that_loses_a_part_keeps_the_rest_as_it_is)
{
    for (const int part : { 0, 1, 2 }) {
        HidingPage page;
        lv_obj_t *const lost = lv_obj_get_child(page.page, part);
        lv_obj_delete(lost);
        page.screen.run(2 * AFTER_MS);
        for (lv_obj_t *const left : { page.bar, page.line, page.content }) {
            if (left != lost) EXPECT_FALSE(lv_obj_has_flag(left, LV_OBJ_FLAG_HIDDEN));
        }
    }
}

TEST(title_bar_stays_when_there_is_no_memory_for_hiding_it)
{
    TitledPage page;
    const int before = timers();
    const size_t held = lvgl_blocks();
    {
        LvglShortage shortage;
        ui_app_page_enable_nav_auto_hide(page.content, AFTER_MS);
        EXPECT_EQ(shortage.refused(), 1);
    }
    EXPECT_EQ(timers(), before);
    EXPECT_EQ(lvgl_blocks(), held);
    page.screen.run(AFTER_MS + 100);
    EXPECT_FALSE(lv_obj_has_flag(page.bar, LV_OBJ_FLAG_HIDDEN));
}

/* There is memory for everything but the timer. What remembers the page may be as large as a timer and is asked for first, so
 * either is refused in one of the rounds. */
TEST(hiding_that_gets_no_timer_leaves_nothing_on_the_page)
{
    for (const int granted_before : { 0, 1 }) {
        TitledPage page;
        const int before = timers();
        const size_t held = lvgl_blocks();
        {
            LvglShortage shortage;
            shortage.allow(64 * 1024);
            shortage.refuse_one_like(lv_timer_get_next(nullptr), granted_before);
            ui_app_page_enable_nav_auto_hide(page.content, AFTER_MS);
            if (!shortage.refused()) {          /* only a timer is that large, and it was refused in the round before */
                EXPECT_EQ(granted_before, 1);
                continue;
            }
        }
        EXPECT_EQ(timers(), before);
        EXPECT_EQ(lvgl_blocks(), held);
    }
}
#endif /* LVGL_HOST_TEST */
