#if defined(LVGL_HOST_TEST)
/**
 * @file  open_and_close_test.cpp
 * @brief The app closed from every state it has, and without memory for its page.
 */
#include "open_steps.h"
#include "tools/host_test.h"

using namespace steps;

struct OpenWithADate : OpenSteps {
    OpenWithADate() : OpenSteps(with_a_date()) {}
    static FakeCounter with_a_date()
    {
        FakeCounter counter;
        counter.has({ 5, 6, 7 });
        return counter;
    }
};

struct OpenSwitchedOff : OpenSteps {
    OpenSwitchedOff() : OpenSteps(switched_off()) {}
    static FakeCounter switched_off()
    {
        FakeCounter counter = OpenWithADate::with_a_date();
        counter.on = counter.can_save = false;
        return counter;
    }
};

TEST(steps_page_closes_properly_from_every_state)
{
    EXPECT_TRUE(closes_properly<OpenSteps>([](OpenSteps &) {}));
    EXPECT_TRUE(closes_properly<OpenWithADate>([](OpenWithADate &open) { open.app.run(2500); }));
    EXPECT_TRUE(closes_properly<OpenWithADate>([](OpenWithADate &open) { open.app.power->screen_off(); }));
    EXPECT_TRUE(closes_properly<OpenSwitchedOff>([](OpenSwitchedOff &) {}));
    EXPECT_TRUE(closes_properly<OpenSwitchedOff>([](OpenSwitchedOff &open) {
        open.app.tap_button();
        open.app.run(TOAST_GOES_MS);                        /* the message stays when the app goes */
    }));
}

/* Not with the simulator's LVGL 9.5: it ends the program itself instead of returning nullptr. */
TEST(steps_page_without_memory_gives_up_and_goes)
{
    if (lv_version_minor() < 6) {
        printf("       skipped with LVGL 9.%d: a build without memory\n", lv_version_minor());
        return;
    }
    FakeCounter counter;
    lv_obj_t *page = lv_obj_create((ScriptedScreen::get(), lv_screen_active()));
    const LeftBehind before = LeftBehind::now();
    AppInstance app = create_screen(counter);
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
    lv_obj_delete(page);
}
#endif /* LVGL_HOST_TEST */
