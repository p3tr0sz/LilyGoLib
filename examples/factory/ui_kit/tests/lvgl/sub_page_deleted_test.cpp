#if defined(LVGL_HOST_TEST)
/**
 * @file  sub_page_deleted_test.cpp
 * @brief What `left` may do while pages are being deleted: by somebody else, with their owner, or after a build that
 *        failed. More of it in sub_page_taken_below_test.cpp.
 */
#include "app_page.h"
#include "ticking_page.h"
#include "tools/host_test.h"
#include "ui_kit/page_slide.h"

#include <new>

static void add_button(lv_obj_t *content) { lv_button_create(content); }

TEST(sub_page_that_is_gone_is_not_called_by_its_back_button_any_more)
{
    AppPage app;
    std::string heard;
    auto lower = std::make_unique<TickingPage>("l", heard);
    lower->open(app.button);
    SubPage upper([&] {
        heard += 'u';
        lower.reset();
    });
    EXPECT_TRUE(upper.open(lower->page.content(), "Upper", add_button));
    app.screen.run(SLIDE_MS);
    lv_obj_t *const lower_page = ui_page_of(lower->page.content());
    lv_obj_delete(ui_page_of(upper.content()));
    EXPECT_EQ(heard, "u");
    EXPECT_TRUE(!lower && !upper.content());
    lv_obj_send_event(ui_page_back_button(lower_page), LV_EVENT_CLICKED, nullptr);     /* still there, its owner is not */
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
    EXPECT_TRUE(upper.open(app.button, "Upper", add_button));
}

/* close() deletes a page that is still on its way from the last time. */
TEST(sub_page_may_be_closed_while_a_widget_of_its_last_page_is_deleted)
{
    AppPage app;
    std::string heard;
    TickingPage twice("t", heard);
    twice.open(app.button);
    lv_obj_t *of_the_last_page = twice.label;
    lv_obj_add_event_cb(of_the_last_page, [](lv_event_t *event) {
        static_cast<TickingPage *>(lv_event_get_user_data(event))->page.close();
    }, LV_EVENT_DELETE, &twice);
    twice.open(app.button);
    lv_obj_delete(of_the_last_page);
    EXPECT_EQ(heard, "tt");
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
}

TEST(sub_page_whose_build_fails_may_be_destroyed_by_its_left)
{
    AppPage app;
    std::unique_ptr<SubPage> page;
    int heard = 0;
    page = std::make_unique<SubPage>([&] {
        heard++;
        page.reset();
    });
    EXPECT_FALSE(page->open(app.button, "Title", [](lv_obj_t *) { throw std::bad_alloc(); }));
    EXPECT_EQ(heard, 1);
    EXPECT_TRUE(!page);
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
}

/* The page below goes with its owner, and `left` of the one over it opens another from there. */
TEST(sub_page_opened_by_left_does_not_go_over_one_that_goes_with_its_owner)
{
    AppPage app;
    SubPage third;
    auto lower = std::make_unique<SubPage>();
    lower->open(app.button, "Lower", add_button);
    lv_obj_t *const on_lower = lower->content();
    SubPage upper([&] { EXPECT_TRUE(third.open(on_lower, "Third", add_button)); });
    upper.open(on_lower, "Upper", add_button);
    app.screen.run(SLIDE_MS);
    lower.reset();
    app.screen.run(SLIDE_MS);
    EXPECT_TRUE(third.content() != nullptr);
    EXPECT_EQ(app.pages_over(), 1u);
    third.close();
    app.screen.run(SLIDE_MS);
}

/* Three pages over each other, and somebody deletes the one in the middle. */
TEST(sub_page_somebody_deletes_hears_it_before_the_one_below_that_left_takes_away)
{
    AppPage app;
    std::string heard;
    auto low = std::make_unique<TickingPage>("l", heard);
    TickingPage middle("m", heard), top("t", heard, [&] { low->page.close(); });
    low->open(app.button);
    middle.open(low->page.content());
    top.open(middle.page.content());
    app.screen.run(SLIDE_MS);
    lv_obj_delete(ui_page_of(middle.page.content()));
    EXPECT_EQ(heard, "tml");
}

TEST(sub_page_somebody_deletes_and_left_opens_again_hears_it_after_all_over_it)
{
    AppPage app;
    std::string heard;
    TickingPage low("l", heard), middle("m", heard);
    TickingPage top("t", heard, [&] { EXPECT_TRUE(low.open(app.button)); });
    low.open(app.button);
    middle.open(low.page.content());
    top.open(middle.page.content());
    app.screen.run(SLIDE_MS);
    lv_obj_delete(ui_page_of(low.page.content()));
    EXPECT_EQ(heard, "tml");
    app.screen.run(SLIDE_MS);
    EXPECT_TRUE(low.page.content() != nullptr);
    EXPECT_EQ(app.pages_over(), 1u);
}
#endif /* LVGL_HOST_TEST */
