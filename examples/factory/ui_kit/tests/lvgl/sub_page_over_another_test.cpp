#if defined(LVGL_HOST_TEST)
/**
 * @file  sub_page_over_another_test.cpp
 * @brief A page that goes takes along those over it: each owner hears it once, the upper ones first, before any widget
 *        goes, whatever the others destroy or open when they hear it.
 */
#include "app_page.h"
#include "ticking_page.h"
#include "tools/host_test.h"

TEST(sub_pages_over_each_other_hear_it_from_the_top_down_at_once)
{
    AppPage app;
    std::string heard;
    TickingPage a("a", heard), b("b", heard), c("c", heard);
    a.open(app.button);
    b.open(a.page.content());
    c.open(b.page.content());
    app.screen.run(SLIDE_MS);
    a.page.close();
    EXPECT_EQ(heard, "cba");
    EXPECT_TRUE(!b.page.content() && !c.page.content());
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(heard, "cba");
    EXPECT_TRUE(a.open(app.button));
    EXPECT_TRUE(c.open(a.page.content()));
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 1u);
    EXPECT_EQ(heard, "cba");
}

TEST(sub_page_over_one_whose_left_destroys_its_owner_hears_it_too)
{
    AppPage app;
    std::string heard;
    std::unique_ptr<TickingPage> lower;
    lower = std::make_unique<TickingPage>("l", heard, [&] { lower.reset(); });
    TickingPage upper("u", heard);
    lower->open(app.button);
    upper.open(lower->page.content());
    app.screen.run(SLIDE_MS);
    lower->page.close();
    EXPECT_EQ(heard, "ul");
    EXPECT_TRUE(upper.page.content() == nullptr);
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(heard, "ul");
    EXPECT_EQ(app.pages_over(), 0u);
}

TEST(sub_page_over_one_whose_owner_is_destroyed_hears_it_too)
{
    AppPage app;
    std::string heard;
    auto lower = std::make_unique<TickingPage>("l", heard);
    TickingPage upper("u", heard);
    lower->open(app.button);
    upper.open(lower->page.content());
    app.screen.run(SLIDE_MS);
    lower.reset();
    EXPECT_EQ(heard, "u");
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
}

/* The one in between waits to hear it when the lowest is destroyed. */
TEST(sub_page_that_waits_to_hear_it_does_so_before_its_widgets_go)
{
    AppPage app;
    std::string heard;
    auto a = std::make_unique<TickingPage>("a", heard);
    TickingPage b("b", heard);
    TickingPage c("c", heard, [&] { a.reset(); });
    a->open(app.button);
    b.open(a->page.content());
    c.open(b.page.content());
    app.screen.run(SLIDE_MS);
    a->page.close();
    EXPECT_EQ(heard, "cb");
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
}

TEST(sub_page_destroyed_by_the_left_of_the_one_over_it_hears_nothing)
{
    AppPage app;
    std::string heard;
    auto a = std::make_unique<TickingPage>("a", heard);
    auto b = std::make_unique<TickingPage>("b", heard);
    TickingPage c("c", heard, [&] { b.reset(); });
    a->open(app.button);
    b->open(a->page.content());
    c.open(b->page.content());
    app.screen.run(SLIDE_MS);
    a->page.close();
    EXPECT_EQ(heard, "ca");
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
}

/* Over the lower page it would go with that one, and hear it a second time. */
TEST(sub_page_opened_again_by_left_does_not_go_over_a_page_that_leaves)
{
    AppPage app;
    std::string heard;
    TickingPage lower("l", heard), upper("u", heard);
    upper.then = [&] {
        if (heard == "u") upper.open(upper.label);
    };
    lower.open(app.button);
    upper.open(lower.page.content());
    app.screen.run(SLIDE_MS);
    lower.page.close();
    EXPECT_EQ(heard, "ul");
    app.screen.run(SLIDE_MS);
    EXPECT_TRUE(upper.page.content() != nullptr);
    EXPECT_EQ(heard, "ul");
    EXPECT_EQ(app.pages_over(), 1u);
}

/* The new page of the lower one must not be the one its `left` cleans up after. */
TEST(sub_page_opened_again_before_it_heard_it_hears_it_first)
{
    AppPage app;
    std::string heard;
    TickingPage lower("l", heard);
    TickingPage upper("u", heard, [&] { lower.open(app.button); });
    lower.open(app.button);
    upper.open(lower.page.content());
    app.screen.run(SLIDE_MS);
    lower.page.close();
    EXPECT_EQ(heard, "ul");
    EXPECT_TRUE(lower.page.content() != nullptr);
    EXPECT_TRUE(lower.timer != nullptr);
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(heard, "ul");
    EXPECT_EQ(app.pages_over(), 1u);
}

/* The one in between still waits. It hears it before the lower one does, and before the new page is there. */
TEST(sub_page_opened_again_lets_all_that_were_over_its_last_page_hear_it_first)
{
    AppPage app;
    std::string heard, before_the_new_page;
    TickingPage a("a", heard), b("b", heard);
    TickingPage c("c", heard, [&] {
        a.open(app.button);
        before_the_new_page = heard;
    });
    a.open(app.button);
    b.open(a.page.content());
    c.open(b.page.content());
    app.screen.run(SLIDE_MS);
    a.page.close();
    EXPECT_EQ(before_the_new_page, "cba");
    EXPECT_EQ(heard, "cba");
    app.screen.run(SLIDE_MS);
    EXPECT_TRUE(a.page.content() != nullptr);
    EXPECT_EQ(app.pages_over(), 1u);
}

/* As an old app does, or one that deletes its page itself. */
TEST(sub_page_over_a_page_somebody_deletes_hears_it_before_its_widgets_go)
{
    AppPage app;
    std::string heard;
    lv_obj_t *old_content = ui_push_page(app.button, "Old");
    TickingPage page("p", heard), next("n", heard);
    page.then = [&] { next.open(page.label); };
    page.open(old_content);
    app.screen.run(SLIDE_MS);
    lv_obj_delete(static_cast<lv_obj_t *>(lv_obj_get_user_data(old_content)));
    EXPECT_EQ(heard, "p");
    EXPECT_TRUE(page.page.content() == nullptr);
    app.screen.run(SLIDE_MS);
    EXPECT_TRUE(next.page.content() != nullptr);
    EXPECT_EQ(heard, "p");
    EXPECT_EQ(app.pages_over(), 1u);
}
#endif /* LVGL_HOST_TEST */
