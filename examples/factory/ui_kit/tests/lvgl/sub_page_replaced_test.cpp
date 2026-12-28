#if defined(LVGL_HOST_TEST)
/**
 * @file  sub_page_replaced_test.cpp
 * @brief open() while a page of the same SubPage is there: the old one is left first, and what its `left` deletes,
 *        destroys or opens does not harm the new one.
 */
#include "app_page.h"
#include "quiet_platform.h"
#include "ticking_page.h"
#include "tools/host_test.h"

static void add_label(lv_obj_t *content) { lv_label_create(content); }

struct Replaced {
    int left = 0;
    SubPage page{ [this] { left++; } };
};

/* Both `from` and the title go when the list is drawn again. */
TEST(sub_page_opened_while_one_is_open_replaces_it)
{
    AppPage app;
    int left = 0;
    lv_obj_t *row = lv_label_create(app.content);
    lv_label_set_text(row, "Lamp");
    SubPage page([&] {
        left++;
        lv_obj_delete(row);
    });
    page.open(app.button, "First", add_label);
    app.screen.run(SLIDE_MS);
    EXPECT_TRUE(page.open(row, lv_label_get_text(row), add_label));
    EXPECT_EQ(left, 1);
    lv_obj_t *second = page.content();
    lv_obj_t *bar = lv_obj_get_child(lv_obj_get_parent(second), 0);
    EXPECT_STREQ(lv_label_get_text(lv_obj_get_child(bar, 1)), "Lamp");
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 1u);
    EXPECT_TRUE(page.content() == second);
}

TEST(sub_page_opened_while_the_last_one_slides_away)
{
    AppPage app;
    Replaced replaced;
    for (int i = 0; i < 3; i++) {
        EXPECT_TRUE(replaced.page.open(app.button, "Title", add_label));
        app.screen.run(30);
        replaced.page.close();
        app.screen.run(30);
    }
    EXPECT_TRUE(replaced.page.open(app.button, "Title", add_label));
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(replaced.left, 3);
    EXPECT_EQ(app.pages_over(), 1u);
    EXPECT_TRUE(replaced.page.content() != nullptr);
}

/* The back key pressed twice: its second click may come for the page that is leaving. */
TEST(sub_page_is_not_closed_by_the_back_button_of_the_last_one)
{
    AppPage app;
    Replaced replaced;
    replaced.page.open(app.button, "First", add_label);
    lv_obj_t *old_back = last_back_button();
    replaced.page.close();
    replaced.page.open(app.button, "Second", add_label);
    lv_obj_send_event(old_back, LV_EVENT_CLICKED, nullptr);
    EXPECT_TRUE(replaced.page.content() != nullptr);
    EXPECT_EQ(replaced.left, 1);
}

/* As a double tap does on a row that opens a page. */
TEST(sub_page_left_may_destroy_its_owner_while_open_replaces_the_page)
{
    AppPage app;
    std::string heard;
    std::unique_ptr<TickingPage> clock;
    clock = std::make_unique<TickingPage>("a", heard, [&] { clock.reset(); });
    EXPECT_TRUE(clock->open(app.button));
    app.screen.run(SLIDE_MS);
    EXPECT_FALSE(clock->open(app.button));
    EXPECT_TRUE(!clock);
    EXPECT_EQ(heard, "a");
    EXPECT_EQ(app.pages_over(), 0u);
    app.screen.run(SLIDE_MS);
}

/* The page that `from` is on, and was to be covered, is gone when the new one comes. */
TEST(sub_page_opens_over_what_is_left_when_left_destroys_the_page_below)
{
    AppPage app;
    std::string heard;
    auto lower = std::make_unique<TickingPage>("l", heard);
    TickingPage upper("u", heard, [&] { lower.reset(); });
    lower->open(app.button);
    lv_obj_t *from = lower->page.content();
    upper.open(from);
    app.screen.run(SLIDE_MS);
    EXPECT_TRUE(upper.open(from));
    EXPECT_EQ(heard, "u");
    EXPECT_TRUE(lv_obj_get_parent(lv_obj_get_parent(upper.page.content())) == app.page());
    app.screen.run(SLIDE_MS);
    EXPECT_TRUE(upper.page.content() != nullptr);
    EXPECT_EQ(app.pages_over(), 1u);
}

/* It still slides, and is deleted to make way before anybody asks where `from` is. */
TEST(sub_page_opened_from_the_last_but_one_which_still_slides_away)
{
    AppPage app;
    SubPage page;
    lv_obj_t *from = nullptr;
    page.open(app.button, "First", [&](lv_obj_t *content) { from = lv_button_create(content); });
    app.screen.run(SLIDE_MS);
    page.close();
    page.open(app.button, "Second", add_label);
    app.screen.run(20);
    EXPECT_TRUE(page.open(from, "Third", add_label));
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 1u);
}

/* The second tap comes before the page has slid in. */
TEST(sub_page_opened_by_a_button_tapped_twice_is_there_once)
{
    AppPage app;
    Replaced replaced;
    lv_obj_add_event_cb(app.button, [](lv_event_t *event) {
        static_cast<Replaced *>(lv_event_get_user_data(event))->page.open(lv_event_get_target_obj(event), "Title", add_label);
    }, LV_EVENT_CLICKED, &replaced);
    for (int i = 0; i < 2; i++) {
        lv_obj_send_event(app.button, LV_EVENT_CLICKED, nullptr);
        app.screen.run(30);
    }
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 1u);
    EXPECT_EQ(replaced.left, 1);
    EXPECT_TRUE(replaced.page.content() != nullptr);
}

static bool is_refusal_logged() { return log_of_test().find("open() refused") != std::string::npos; }
static bool is_toast_shown() { return lv_obj_get_child_count(lv_layer_top()) > 0; }

/* sub_page.h: open() called by a `left` or build() of its own open() does nothing. Its page would have been replaced at
 * once by the one that is on its way, so a page here is built twice, and left as often. */
TEST(sub_page_does_not_open_in_its_left_while_open_replaces_it)
{
    AppPage app;
    app.screen.run(2000);
    log_of_test().clear();
    std::string heard;
    int opened = 0;
    TickingPage page("a", heard);
    page.then = [&] { opened += page.open(app.other_button); };
    page.open(app.button);
    app.screen.run(SLIDE_MS);
    EXPECT_TRUE(page.open(app.button));
    EXPECT_EQ(opened, 0);
    EXPECT_TRUE(is_refusal_logged());
    EXPECT_FALSE(is_toast_shown());
    EXPECT_EQ(heard, "a");
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 1u);
    page.then = nullptr;
    page.page.close();
    EXPECT_EQ(heard, "aa");
}

/* The same rule: the page being built stays, and the one asked for in its build() does not come. */
TEST(sub_page_does_not_open_while_it_is_built)
{
    AppPage app;
    app.screen.run(2000);
    log_of_test().clear();
    Replaced replaced;
    bool is_inner_open = true;
    EXPECT_TRUE(replaced.page.open(app.button, "Outer", [&](lv_obj_t *content) {
        is_inner_open = replaced.page.open(app.button, "Inner", add_label);
        lv_label_create(content);
    }));
    EXPECT_FALSE(is_inner_open);
    EXPECT_TRUE(is_refusal_logged());
    EXPECT_FALSE(is_toast_shown());
    EXPECT_EQ(replaced.left, 0);
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 1u);
    EXPECT_EQ(lv_obj_get_child_count(replaced.page.content()), 1u);
}
#endif /* LVGL_HOST_TEST */
