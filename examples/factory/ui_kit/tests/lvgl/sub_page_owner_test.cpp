#if defined(LVGL_HOST_TEST)
/**
 * @file  sub_page_owner_test.cpp
 * @brief Sub-pages whose owner goes: the whole app in any state, or only the object that has the page. Then nobody hears
 *        that the page was left, and no widget is there any more that could call into the owner.
 */
#include "app_on_page.h"
#include "app_page.h"
#include "tools/host_test.h"
#include "ui_kit/sub_page.h"

namespace {

/* Every widget it makes points back to it, as those of an app do. */
struct Screen {
    int left = 0;
    int *left_after_the_end;
    SubPage outer{ [this] { was_left(); } };
    SubPage inner{ [this] { was_left(); } };

    explicit Screen(int &after_the_end) : left_after_the_end(&after_the_end) {}
    ~Screen() { *left_after_the_end = -left; }

    void was_left()
    {
        left++;
        ++*left_after_the_end;
    }

    void open(SubPage &page, lv_obj_t *from)
    {
        page.open(from, "Title", [this](lv_obj_t *content) {
            lv_obj_t *button = lv_button_create(content);
            const auto count = [](lv_event_t *event) { static_cast<Screen *>(lv_event_get_user_data(event))->events++; };
            lv_obj_add_event_cb(button, count, LV_EVENT_CLICKED, this);
            lv_obj_add_event_cb(button, count, LV_EVENT_DRAW_MAIN, this);
        });
    }

    void open_both(lv_obj_t *from)
    {
        open(outer, from);
        open(inner, outer.content());
    }

    int events = 0;
};

/* 0: nothing was said during or after the end of the app. */
int left_while_closing(const std::function<void(AppPage &, Screen &)> &prepare)
{
    AppPage app;
    int after_the_end = 0;
    auto screen = std::make_unique<Screen>(after_the_end);
    prepare(app, *screen);
    app.close([&] { screen.reset(); });
    return after_the_end;
}

}   // namespace

TEST(app_closing_with_a_sub_page_open_says_nothing)
{
    EXPECT_EQ(left_while_closing([](AppPage &app, Screen &screen) {
        screen.open(screen.outer, app.button);
        app.screen.run(SLIDE_MS);
    }), 0);
}

TEST(app_closing_while_a_sub_page_slides_in_says_nothing)
{
    EXPECT_EQ(left_while_closing([](AppPage &app, Screen &screen) {
        screen.open(screen.outer, app.button);
        app.screen.run(50);
    }), 0);
}

TEST(app_closing_while_a_sub_page_slides_away_says_nothing_more)
{
    EXPECT_EQ(left_while_closing([](AppPage &app, Screen &screen) {
        screen.open(screen.outer, app.button);
        app.screen.run(SLIDE_MS);
        go_back();
        app.screen.run(50);
        EXPECT_EQ(screen.left, 1);
        *screen.left_after_the_end = 1;
    }), -1);
}

TEST(app_closing_with_two_sub_pages_over_each_other_says_nothing)
{
    EXPECT_EQ(left_while_closing([](AppPage &app, Screen &screen) {
        screen.open_both(app.button);
        app.screen.run(SLIDE_MS);
    }), 0);
}

/* The other order of the members: the lower page goes first, and takes the upper one along. */
TEST(app_closing_with_the_lower_sub_page_first_says_nothing)
{
    EXPECT_EQ(left_while_closing([](AppPage &app, Screen &screen) {
        screen.open(screen.inner, app.button);
        screen.open(screen.outer, screen.inner.content());
        app.screen.run(SLIDE_MS);
    }), 0);
}

TEST(sub_page_goes_with_its_owner_while_the_app_goes_on)
{
    AppPage app;
    int after_the_end = 0;
    auto screen = std::make_unique<Screen>(after_the_end);
    screen->open_both(app.button);
    app.screen.run(SLIDE_MS);
    screen.reset();
    EXPECT_EQ(app.pages_over(), 0u);
    EXPECT_EQ(after_the_end, 0);
    app.screen.run(SLIDE_MS);
}

TEST(sub_page_that_slides_away_goes_with_its_owner_too)
{
    AppPage app;
    int after_the_end = 0;
    auto screen = std::make_unique<Screen>(after_the_end);
    screen->open(screen->outer, app.button);
    app.screen.run(SLIDE_MS);
    screen->outer.close();
    screen.reset();
    EXPECT_EQ(app.pages_over(), 0u);
    app.screen.run(SLIDE_MS);
}

TEST(sub_page_left_may_destroy_its_owner)
{
    AppPage app;
    std::unique_ptr<SubPage> page;
    int left = 0;
    page = std::make_unique<SubPage>([&] {
        page.reset();
        left++;                 /* the function goes on after its owner is gone */
    });
    page->open(app.button, "Title", [](lv_obj_t *content) { lv_label_create(content); });
    app.screen.run(SLIDE_MS);
    go_back();
    EXPECT_EQ(left, 1);
    EXPECT_TRUE(!page);
    EXPECT_EQ(app.pages_over(), 0u);
}

/* The lower one slides away with the upper one on it; that one was left too, just later. */
TEST(sub_page_goes_with_the_one_below_and_says_so)
{
    AppPage app;
    int after_the_end = 0;
    Screen screen(after_the_end);
    screen.open_both(app.button);
    app.screen.run(SLIDE_MS);
    screen.outer.close();
    EXPECT_EQ(screen.left, 1);
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(screen.left, 2);
    EXPECT_TRUE(screen.inner.content() == nullptr);
    EXPECT_EQ(app.pages_over(), 0u);
    screen.open_both(app.button);
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 1u);
}

TEST(two_sub_pages_over_each_other_are_left_one_by_one)
{
    AppPage app;
    int after_the_end = 0;
    Screen screen(after_the_end);
    screen.open_both(app.button);
    lv_obj_t *lower_back = lv_obj_get_child(lv_obj_get_child(lv_obj_get_parent(screen.outer.content()), 0), 0);
    app.screen.run(SLIDE_MS);
    go_back();
    app.screen.run(SLIDE_MS);
    EXPECT_TRUE(screen.inner.content() == nullptr);
    EXPECT_TRUE(screen.outer.content() != nullptr);
    lv_obj_send_event(lower_back, LV_EVENT_CLICKED, nullptr);
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(screen.left, 2);
    EXPECT_EQ(app.pages_over(), 0u);
}

TEST(sub_pages_leave_no_memory_behind)
{
    AppPage app;
    size_t blocks = 0;
    for (int round = 0; round < 10; round++) {
        {
            int after_the_end = 0;
            Screen screen(after_the_end);
            screen.open_both(app.button);
            app.screen.run(SLIDE_MS);
            if (round % 2) screen.outer.close();
        }
        app.screen.run(SLIDE_MS);
        if (round == 1) blocks = lvgl_blocks();
    }
    EXPECT_TRUE(lvgl_blocks() <= blocks);
}
#endif /* LVGL_HOST_TEST */
