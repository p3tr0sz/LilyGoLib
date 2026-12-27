#if defined(LVGL_HOST_TEST)
/**
 * @file  level_listener_test.cpp
 * @brief The listener of a level lives until it returns, may delete the page when it runs inside another one, and hears
 *        of a finger that is reset while the app stays.
 */
#include "level_on_page.h"
#include "tools/host_test.h"

#include <memory>

/* What the lambda holds would go with its owner: it is read after that. */
TEST(level_listener_lives_until_it_returns)
{
    for (const bool is_let_go : { false, true }) {
        AppPage app;
        std::unique_ptr<LevelPage> page;
        std::string said;
        const std::string held = "what the listener holds, too long for the small buffer of a string";
        const auto hear = [&said, &page, held](int32_t) {
            page.reset();
            said = held;
        };
        page = std::make_unique<LevelPage>(is_let_go ? LevelListener{ nullptr, hear } : LevelListener{ hear, nullptr });
        page->open(app.button, "Effect", EFFECTS, 10);
        app.screen.run(SLIDE_MS);
        const LevelWidgets level(app);
        level.tap(level.plus);
        EXPECT_EQ(said, held);
        app.screen.run(SLIDE_MS);
    }
}

/* `moves` moves the bar once more, and deletes the page when it hears of that. */
TEST(level_page_may_be_deleted_by_a_listener_inside_a_listener)
{
    AppPage app;
    int moves = 0;
    LevelPage page{ { [&](int32_t) {
        lv_obj_t *const top = lv_obj_get_child(app.page(), -1);
        if (++moves == 1) {
            uint32_t key = LV_KEY_RIGHT;
            lv_obj_send_event(find_widget(top, &lv_slider_class), LV_EVENT_KEY, &key);
        } else if (moves == 2) {
            lv_obj_delete(top);
        }
    }, nullptr } };
    page.open(app.button, "Effect", EFFECTS, 10);
    app.screen.run(SLIDE_MS);
    const LevelWidgets level(app);
    level.tap(level.plus);
    EXPECT_EQ(moves, 2);
    EXPECT_FALSE(page.is_open());
    app.screen.run(SLIDE_MS);
}

/* As the shell does it, but the app stays. LVGL says nothing more when the finger lifts then. */
TEST(level_is_let_go_once_when_its_finger_is_reset)
{
    for (const bool is_on_the_bar : { true, false }) {
        AppPage app;
        LevelOwner owner;
        owner.open(app);
        const LevelWidgets level(app);
        if (is_on_the_bar) {
            level.drag(40);
        } else {
            level.press(level.plus);
            app.screen.run(900);
        }
        EXPECT_EQ(times_let_go(owner.heard), 0);
        lv_indev_wait_release(app.screen.finger.device);
        lv_indev_reset(app.screen.finger.device, nullptr);
        app.screen.run(20);
        level.lift();
        app.screen.run(100);
        EXPECT_EQ(times_let_go(owner.heard), 1);
    }
}
#endif /* LVGL_HOST_TEST */
