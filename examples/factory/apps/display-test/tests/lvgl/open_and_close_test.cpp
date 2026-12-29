#if defined(LVGL_HOST_TEST)
/**
 * @file  open_and_close_test.cpp
 * @brief The app closed from every state it has, and without memory for its page.
 */
#include "open_display_test.h"
#include "services/display/display.h"
#include "tools/host_test.h"

using namespace display_test;

TEST(display_test_closes_properly_from_every_state_of_the_watch)
{
    EXPECT_TRUE(closes_properly<OpenCaption>([](OpenCaption &) {}));
    EXPECT_TRUE(closes_properly<OpenCaption>([](OpenCaption &open) { open.run(2100); }));
    EXPECT_TRUE(closes_properly<OpenCaption>([](OpenCaption &open) { open.app.power->screen_off(); }));
    EXPECT_TRUE(closes_properly<OpenCaption>([](OpenCaption &open) { open.screen.press(open.screen.finger, 200, 200); }));
    EXPECT_TRUE(closes_properly<OpenCaption>([](OpenCaption &open) {
        open.screen.lift(open.screen.finger);
        open.hold(200, 200);
        open.press_button(ButtonPress::LongPress);
    }));
}

TEST(display_test_closes_properly_from_every_state_of_the_panel)
{
    typedef OpenPanel<Board::S3> Small;
    typedef OpenPanel<Board::Pager> Pager;
    EXPECT_TRUE(closes_properly<Small>([](Small &) {}));
    EXPECT_TRUE(closes_properly<Small>([](Small &open) { open.hold(120, 60); }));
    EXPECT_TRUE(closes_properly<Pager>([](Pager &) {}));
    EXPECT_TRUE(closes_properly<Pager>([](Pager &open) { open.press_key('h'); }));
    EXPECT_TRUE(closes_properly<Pager>([](Pager &open) {
        open.press_key('h');
        open.press_encoder();
    }));
}

/* Not with the simulator's LVGL 9.5: it ends the program itself instead of returning nullptr. */
TEST(display_test_without_memory_gives_up_and_goes)
{
    if (lv_version_minor() < 6) {
        printf("       skipped with LVGL 9.%d: a build without memory\n", lv_version_minor());
        return;
    }
    for (AppInstance (*const create)(AppCloser &) : { create_caption_screen, create_panel_screen }) {
        lv_obj_t *const page = lv_obj_create((ScriptedScreen::get(), lv_screen_active()));
        const LeftBehind before = LeftBehind::now();
        OpenScreen::Closer closer;
        AppInstance app = create(closer);
        bool has_thrown = false;
        try {
            LvglShortage nothing_left;
            app.screen->build(page);
        } catch (const std::bad_alloc &) {
            has_thrown = true;
        }
        EXPECT_TRUE(has_thrown);
        app.screen.reset();
        EXPECT_EQ(LeftBehind::now().timers, before.timers);
        EXPECT_TRUE(display_may_go_dark());
        lv_obj_delete(page);
    }
}
#endif /* LVGL_HOST_TEST */
