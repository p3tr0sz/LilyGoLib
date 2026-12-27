#if defined(LVGL_HOST_TEST)
/**
 * @file  sub_page_app_closing_test.cpp
 * @brief Sub-pages while their app closes: nobody is told, whatever still calls into them, no memory is needed, and the
 *        next app starts as if nothing had been.
 */
#include "app_page.h"
#include "ticking_page.h"
#include "tools/host_test.h"

static void add_button(lv_obj_t *content) { lv_button_create(content); }

TEST(sub_pages_of_several_objects_hear_nothing_when_the_app_closes)
{
    AppPage app;
    std::string heard;
    auto lower = std::make_unique<TickingPage>("l", heard);
    TickingPage upper("u", heard);
    lower->open(app.button);
    upper.open(lower->page.content());
    app.screen.run(SLIDE_MS);
    app.close([&] {
        upper.timer.reset();
        lower->page.close();
        lower.reset();
    });
    EXPECT_EQ(heard, "");
}

/* A field that hears of the focus going closes the page. */
TEST(sub_page_closed_by_a_field_that_loses_the_focus_hears_nothing_when_the_app_closes)
{
    AppPage app;
    int left = 0;
    auto page = std::make_unique<SubPage>([&] { left++; });
    page->open(app.button, "Title", [&](lv_obj_t *content) {
        lv_obj_t *field = lv_textarea_create(content);
        lv_obj_add_event_cb(field, [](lv_event_t *event) {
            static_cast<SubPage *>(lv_event_get_user_data(event))->close();
        }, LV_EVENT_DEFOCUSED, page.get());
        lv_group_focus_obj(field);
    });
    app.close([&] { page.reset(); });
    EXPECT_EQ(left, 0);
}

/* The page of the app itself is deleted without the shell: that is no closing. */
TEST(sub_page_hears_it_once_when_somebody_deletes_the_page_of_the_app)
{
    ScriptedScreen::get();
    int left = 0;
    SubPage page([&] { left++; });
    {
        AppPage app;
        page.open(app.button, "Title", add_button);
        app.screen.run(SLIDE_MS);
        lv_obj_delete(app.page());
        app.content = nullptr;
    }
    ScriptedScreen::get().run(SLIDE_MS);
    EXPECT_EQ(left, 1);
    EXPECT_TRUE(page.content() == nullptr);
}

/* A page opened and closed in this app tells its owner, once. */
static void expect_told(AppPage &app)
{
    std::string heard;
    TickingPage page("p", heard);
    EXPECT_TRUE(page.open(app.button));
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(heard, "");
    page.page.close();
    EXPECT_EQ(heard, "p");
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(heard, "p");
}

static void close_with_a_page_open(AppPage &app, uint32_t after_ms)
{
    auto page = std::make_unique<SubPage>();
    page->open(app.button, "Title", add_button);
    app.screen.run(after_ms);
    app.close([&] { page.reset(); });
}

TEST(sub_page_of_the_next_app_tells_its_owner_again)
{
    for (uint32_t after_ms : { 0u, SLIDE_MS }) {
        {
            AppPage first;
            close_with_a_page_open(first, after_ms);
        }
        AppPage second;
        expect_told(second);
    }
}

/* The shell lets go of the page of an app that could not be built, too. */
TEST(sub_page_tells_its_owner_again_after_an_app_that_did_not_open)
{
    {
        AppPage first;
        close_with_a_page_open(first, SLIDE_MS);
    }
    {
        AppPage failed;
        failed.close([] {});
    }
    AppPage next;
    expect_told(next);
}

/* An owner that is kept from one app to the next, as an old app keeps its own: nothing of the first closing sticks. */
TEST(sub_page_that_outlives_its_app_tells_its_owner_in_the_next)
{
    ScriptedScreen::get();
    int left = 0;
    SubPage page([&] { left++; });
    {
        AppPage first;
        page.open(first.button, "Title", add_button);
        first.screen.run(SLIDE_MS);
        first.close([] {});
    }
    EXPECT_EQ(left, 0);
    EXPECT_TRUE(page.content() == nullptr);
    AppPage second;
    EXPECT_TRUE(page.open(second.button, "Title", add_button));
    page.close();
    EXPECT_EQ(left, 1);
}

/* On the watch the first refusal restarts the firmware. */
TEST(sub_page_goes_with_its_app_when_there_is_hardly_any_memory)
{
    for (size_t allowed = 0; allowed <= 4096; allowed += 512) {
        AppPage app;
        auto page = std::make_unique<SubPage>();
        page->open(app.button, "Title", add_button);
        app.screen.run(SLIDE_MS);
        LvglShortage shortage;
        shortage.allow(allowed);
        ui_release_app_page(app.content);
        page.reset();
        ui_destroy_app_page(app.content);
        app.content = nullptr;
        EXPECT_EQ(shortage.refused(), 0);
    }
}
#endif /* LVGL_HOST_TEST */
