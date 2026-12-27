#if defined(LVGL_HOST_TEST)
/**
 * @file  sub_page_owner_of_two_test.cpp
 * @brief One object with two SubPages, one over the other, that is destroyed in the `left` of the upper one. After that it
 *        hears nothing more: the lower page is a member of an object that is half gone.
 */
#include "app_page.h"
#include "quiet_platform.h"
#include "ticking_page.h"
#include "tools/host_test.h"

namespace {

/* In the right order: item lies over list. What `left` of the list cleans up goes before it. */
struct ListAndItem {
    std::string &heard;
    std::function<void()> item_left;
    SubPage list{ [this] {
        heard += "l";
        rows->clear();
    } };
    SubPage item{ [this] {
        heard += "i";
        const std::function<void()> next = item_left;       /* it destroys this object */
        next();
    } };
    std::unique_ptr<std::string> rows = std::make_unique<std::string>("rows");

    ListAndItem(std::string &all_heard, std::function<void()> then) : heard(all_heard), item_left(std::move(then)) {}
};

void add_label(lv_obj_t *content) { lv_label_create(content); }

}   // namespace

TEST(sub_page_below_the_one_whose_left_destroys_their_object_hears_nothing)
{
    AppPage app;
    std::string heard;
    std::unique_ptr<ListAndItem> both;
    both = std::make_unique<ListAndItem>(heard, [&] { both.reset(); });
    both->list.open(app.button, "List", add_label);
    both->item.open(both->list.content(), "Item", add_label);
    app.screen.run(SLIDE_MS);
    both->list.close();
    EXPECT_EQ(heard, "i");
    EXPECT_TRUE(!both);
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
}

TEST(sub_page_below_the_one_whose_left_closes_the_app_hears_nothing)
{
    AppPage app;
    std::string heard;
    std::unique_ptr<ListAndItem> both;
    both = std::make_unique<ListAndItem>(heard, [&] { app.close([&] { both.reset(); }); });
    both->list.open(app.button, "List", add_label);
    both->item.open(both->list.content(), "Item", add_label);
    app.screen.run(SLIDE_MS);
    both->list.close();
    EXPECT_EQ(heard, "i");
    EXPECT_TRUE(!both && !app.content);
}

/* The page in between belongs to an object that lives on, and has a timer to stop. */
TEST(sub_page_of_another_object_between_the_two_still_hears_it_once)
{
    AppPage app;
    std::string heard;
    std::unique_ptr<ListAndItem> both;
    both = std::make_unique<ListAndItem>(heard, [&] { both.reset(); });
    TickingPage between("b", heard);
    both->list.open(app.button, "List", add_label);
    between.open(both->list.content());
    both->item.open(between.page.content(), "Item", add_label);
    app.screen.run(SLIDE_MS);
    both->list.close();
    EXPECT_EQ(heard, "ib");
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(heard, "ib");
    EXPECT_EQ(app.pages_over(), 0u);
}

/* It waits to hear of its page when the app closes. Its owner goes later than the page. */
TEST(sub_page_that_waits_to_hear_it_does_not_once_the_app_closes)
{
    AppPage app;
    std::string heard;
    TickingPage lower("l", heard), upper("u", heard);
    upper.then = [&] {
        lower.timer.reset();
        app.close([] {});
    };
    lower.open(app.button);
    upper.open(lower.page.content());
    app.screen.run(SLIDE_MS);
    lower.page.close();
    EXPECT_EQ(heard, "u");
}

/* Closing another page in `left` tells the owner of that one, and not already the next in line. */
TEST(sub_page_closed_in_left_does_not_tell_the_owners_of_other_pages)
{
    AppPage app;
    std::string heard, when_closed;
    TickingPage lower("l", heard), upper("u", heard), beside("b", heard);
    upper.then = [&] {
        beside.page.close();
        when_closed = heard;
    };
    beside.open(app.button);
    lower.open(app.button);
    upper.open(lower.page.content());
    app.screen.run(SLIDE_MS);
    lower.page.close();
    EXPECT_EQ(when_closed, "ub");
    EXPECT_EQ(heard, "ubl");
}

/* open() while the SubPage is destroyed would leave a page behind that belongs to nobody. */
TEST(sub_page_does_not_open_while_it_is_destroyed)
{
    AppPage app;
    app.screen.run(2000);
    log_of_test().clear();
    std::string heard;
    bool is_open = true;
    auto lower = std::make_unique<SubPage>();
    SubPage *const going = lower.get();
    TickingPage upper("u", heard, [&] { is_open = going->open(app.button, "Again", add_label); });
    lower->open(app.button, "Lower", add_label);
    upper.open(lower->content());
    app.screen.run(SLIDE_MS);
    lower.reset();
    EXPECT_EQ(heard, "u");
    EXPECT_FALSE(is_open);
    EXPECT_TRUE(log_of_test().find("open() refused") != std::string::npos);
    EXPECT_EQ(lv_obj_get_child_count(lv_layer_top()), 0u);          /* no toast */
    EXPECT_EQ(app.pages_over(), 0u);
    SubPage next;
    EXPECT_TRUE(next.open(app.button, "Next", add_label));          /* the row of open pages is in order */
    next.close();
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
}
#endif /* LVGL_HOST_TEST */
