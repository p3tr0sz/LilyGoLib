#if defined(LVGL_HOST_TEST)
/**
 * @file  sub_page_below_a_deleted_one_test.cpp
 * @brief `left` may take the page below away, also when its own page is not slid away but deleted. LVGL never comes
 *        back when it is to delete a widget around one that it is just deleting.
 */
#include "app_page.h"
#include "ticking_page.h"
#include "tools/host_test.h"
#include "ui_kit/page.h"
#include "ui_kit/page_slide.h"

#include <new>

TEST(sub_page_whose_build_fails_may_take_the_one_below_away_in_left)
{
    AppPage app;
    std::string heard;
    auto lower = std::make_unique<TickingPage>("l", heard);
    lower->open(app.button);
    app.screen.run(SLIDE_MS);
    SubPage upper([&] {
        heard += 'u';
        lower.reset();
    });
    EXPECT_TRUE(!upper.open(lower->page.content(), "Upper", [](lv_obj_t *) { throw std::bad_alloc(); }));
    EXPECT_EQ(heard, "u");
    EXPECT_TRUE(!lower && !upper.content());
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
}

TEST(sub_page_somebody_deletes_may_take_the_one_below_away_in_left)
{
    AppPage app;
    std::string heard;
    auto lower = std::make_unique<TickingPage>("l", heard);
    lower->open(app.button);
    SubPage upper([&] {
        heard += 'u';
        lower.reset();
    });
    EXPECT_TRUE(upper.open(lower->page.content(), "Upper", [](lv_obj_t *content) { lv_button_create(content); }));
    app.screen.run(SLIDE_MS);
    lv_obj_t *lower_page = static_cast<lv_obj_t *>(lv_obj_get_user_data(lower->page.content()));
    lv_obj_delete(static_cast<lv_obj_t *>(lv_obj_get_user_data(upper.content())));
    EXPECT_EQ(heard, "u");
    EXPECT_TRUE(!lower && !upper.content());
    lv_obj_send_event(ui_page_back_button(lower_page), LV_EVENT_CLICKED, nullptr);     /* still there, its owner is not */
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
    EXPECT_TRUE(upper.open(app.button, "Upper", [](lv_obj_t *content) { lv_button_create(content); }));
}

TEST(sub_page_on_a_page_of_the_old_kind_may_take_the_one_below_away_in_left)
{
    AppPage app;
    std::string heard;
    auto lower = std::make_unique<TickingPage>("l", heard);
    lower->open(app.button);
    lv_obj_t *old_content = ui_push_page(lower->page.content(), "Old");
    SubPage upper([&] {
        heard += 'u';
        lower->page.close();
        lower.reset();
    });
    EXPECT_TRUE(upper.open(old_content, "Upper", [](lv_obj_t *content) { lv_button_create(content); }));
    app.screen.run(SLIDE_MS);
    ui_pop_page(old_content);
    app.screen.run(2 * SLIDE_MS);
    EXPECT_EQ(heard, "ul");
    EXPECT_TRUE(!lower && !upper.content());
    EXPECT_EQ(app.pages_over(), 0u);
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
#endif /* LVGL_HOST_TEST */
