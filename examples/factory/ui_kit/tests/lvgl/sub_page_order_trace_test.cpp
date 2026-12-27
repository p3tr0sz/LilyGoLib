#if defined(LVGL_HOST_TEST)
/**
 * @file  sub_page_order_trace_test.cpp
 * @brief Two SubPages in one object, declared in the wrong order (sub_page.h): a line in the log says so.
 */
#include "app_page.h"
#include "quiet_platform.h"
#include "tools/host_test.h"
#include "ui_kit/sub_page.h"

static void add_label(lv_obj_t *content) { lv_label_create(content); }

/* `second` is declared after `first`, so it is destroyed before it. */
struct Two {
    SubPage first, second;

    static void open_both(AppPage &app, SubPage &below, SubPage &over)
    {
        below.open(app.button, "Below", add_label);
        over.open(below.content(), "Over", add_label);
        app.screen.run(SLIDE_MS);
        log_of_test().clear();
    }
};

static bool is_order_blamed() { return log_of_test().find("declare it after") != std::string::npos; }

TEST(sub_page_declared_before_the_one_it_lies_over_is_named_in_the_log)
{
    AppPage app;
    auto two = std::make_unique<Two>();
    Two::open_both(app, two->second, two->first);
    two.reset();
    EXPECT_TRUE(is_order_blamed());
}

TEST(sub_page_declared_after_the_one_it_lies_over_is_not)
{
    AppPage app;
    auto two = std::make_unique<Two>();
    Two::open_both(app, two->first, two->second);
    two.reset();
    EXPECT_FALSE(is_order_blamed());
}

/* Nobody hears `left` then, so the order does no harm. */
TEST(sub_pages_in_the_wrong_order_do_no_harm_when_the_app_closes)
{
    AppPage app;
    auto two = std::make_unique<Two>();
    Two::open_both(app, two->second, two->first);
    app.close([&] { two.reset(); });
    EXPECT_FALSE(is_order_blamed());
}

/* An owner of its own, which is still whole when it hears that its page was left. */
TEST(sub_page_of_another_object_destroyed_later_is_not_named)
{
    AppPage app;
    auto below = std::make_unique<SubPage>();
    auto over = std::make_unique<SubPage>(), beside = std::make_unique<SubPage>();
    Two::open_both(app, *below, *over);
    below.reset();
    beside.reset();
    app.screen.run(50);
    over.reset();
    EXPECT_FALSE(is_order_blamed());
}
#endif /* LVGL_HOST_TEST */
