#if defined(LVGL_HOST_TEST)
/**
 * @file  sub_page_test.cpp
 * @brief A SubPage from opening to the end, whichever way it goes: back, closed, by its owner or by the app. The address
 *        checker of the host tests ends a test that uses a page or an owner that is gone.
 */
#include "app_page.h"
#include "tools/host_test.h"
#include "ui_kit/sub_page.h"

#include <string>

static void add_label(lv_obj_t *content) { lv_label_create(content); }

struct Opener {
    int left = 0;
    SubPage page{ [this] { left++; } };
};

TEST(sub_page_slides_in_over_the_page_of_the_app)
{
    AppPage app;
    Opener opener;
    EXPECT_TRUE(opener.page.content() == nullptr);
    EXPECT_TRUE(opener.page.open(app.button, "Title", add_label));
    EXPECT_EQ(app.pages_over(), 1u);
    lv_obj_t *page = lv_obj_get_parent(opener.page.content());
    EXPECT_TRUE(lv_obj_get_parent(page) == app.page());
    EXPECT_EQ(lv_obj_get_style_x(page, LV_PART_MAIN), lv_display_get_horizontal_resolution(nullptr));
    EXPECT_EQ(lv_obj_get_child_count(opener.page.content()), 1u);
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(lv_obj_get_style_x(page, LV_PART_MAIN), 0);
    EXPECT_EQ(opener.left, 0);
}

TEST(sub_page_left_by_going_back_says_so_once_and_slides_away)
{
    AppPage app;
    Opener opener;
    opener.page.open(app.button, "Title", add_label);
    app.screen.run(SLIDE_MS);
    go_back();
    EXPECT_EQ(opener.left, 1);
    EXPECT_TRUE(opener.page.content() == nullptr);
    EXPECT_EQ(app.pages_over(), 1u);
    go_back();
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
    EXPECT_EQ(opener.left, 1);
}

TEST(sub_page_closed_twice_says_so_once)
{
    AppPage app;
    Opener opener;
    opener.page.close();
    EXPECT_EQ(opener.left, 0);
    opener.page.open(app.button, "Title", add_label);
    opener.page.close();
    opener.page.close();
    app.screen.run(SLIDE_MS);
    opener.page.close();
    EXPECT_EQ(opener.left, 1);
    EXPECT_EQ(app.pages_over(), 0u);
}

/* The swipe moves the page and brings it back: nobody clicks the back button. */
TEST(sub_page_stays_open_after_a_cancelled_back_swipe)
{
    AppPage app;
    Opener opener;
    opener.page.open(app.button, "Title", add_label);
    app.screen.run(SLIDE_MS);
    lv_obj_t *page = lv_obj_get_parent(opener.page.content());
    lv_obj_set_x(page, 150);
    app.screen.run(50);
    lv_obj_set_x(page, 0);
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(opener.left, 0);
    EXPECT_TRUE(opener.page.content() != nullptr);
    go_back();
    EXPECT_EQ(opener.left, 1);
}

TEST(sub_page_may_be_closed_by_a_callback_of_its_own_widget)
{
    AppPage app;
    Opener opener;
    lv_obj_t *button = nullptr;
    opener.page.open(app.button, "Title", [&](lv_obj_t *content) {
        button = lv_button_create(content);
        lv_obj_add_event_cb(button, [](lv_event_t *event) {
            static_cast<Opener *>(lv_event_get_user_data(event))->page.close();
        }, LV_EVENT_CLICKED, &opener);
    });
    lv_obj_send_event(button, LV_EVENT_CLICKED, nullptr);
    lv_obj_send_event(button, LV_EVENT_CLICKED, nullptr);       /* still there while it slides */
    EXPECT_EQ(opener.left, 1);
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
}

TEST(sub_page_may_be_closed_while_it_is_built)
{
    AppPage app;
    Opener opener;
    EXPECT_TRUE(opener.page.open(app.button, "Title", [&](lv_obj_t *content) {
        opener.page.close();
        lv_label_create(content);
    }));
    EXPECT_TRUE(opener.page.content() == nullptr);
    EXPECT_EQ(opener.left, 1);
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
}

TEST(sub_page_may_be_closed_again_in_left)
{
    AppPage app;
    int left = 0;
    SubPage *closed = nullptr;
    SubPage page([&] {
        left++;
        closed->close();
    });
    closed = &page;
    page.open(app.button, "Title", add_label);
    page.close();
    EXPECT_EQ(left, 1);
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
}

TEST(sub_page_left_may_open_another_one)
{
    AppPage app;
    SubPage next;
    SubPage first([&] { next.open(app.button, "Next", add_label); });
    first.open(app.button, "First", add_label);
    app.screen.run(SLIDE_MS);
    go_back();
    EXPECT_TRUE(next.content() != nullptr);
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 1u);
    EXPECT_TRUE(next.content() != nullptr);
}

/* `from` is on the page that is leaving, so the new one has to go over the one below. */
TEST(sub_page_left_may_open_itself_again_from_its_own_widget)
{
    AppPage app;
    int left = 0;
    SubPage *again = nullptr;
    lv_obj_t *from = nullptr;
    SubPage page([&] {
        if (++left == 1) again->open(from, "Again", add_label);
    });
    again = &page;
    page.open(app.button, "First", [&](lv_obj_t *content) { from = lv_label_create(content); });
    app.screen.run(SLIDE_MS);
    page.close();
    EXPECT_TRUE(page.content() != nullptr);
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 1u);
    EXPECT_TRUE(page.content() != nullptr);
    EXPECT_EQ(left, 1);
}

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
    Opener opener;
    for (int i = 0; i < 3; i++) {
        EXPECT_TRUE(opener.page.open(app.button, "Title", add_label));
        app.screen.run(30);
        opener.page.close();
        app.screen.run(30);
    }
    EXPECT_TRUE(opener.page.open(app.button, "Title", add_label));
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(opener.left, 3);
    EXPECT_EQ(app.pages_over(), 1u);
    EXPECT_TRUE(opener.page.content() != nullptr);
}

/* The back key pressed twice: its second click may come for the page that is leaving. */
TEST(sub_page_is_not_closed_by_the_back_button_of_the_last_one)
{
    AppPage app;
    Opener opener;
    opener.page.open(app.button, "First", add_label);
    lv_obj_t *old_back = s_back_button;
    opener.page.close();
    opener.page.open(app.button, "Second", add_label);
    lv_obj_send_event(old_back, LV_EVENT_CLICKED, nullptr);
    EXPECT_TRUE(opener.page.content() != nullptr);
    EXPECT_EQ(opener.left, 1);
}

TEST(sub_page_says_that_it_was_left_when_somebody_else_popped_it)
{
    AppPage app;
    Opener opener;
    opener.page.open(app.button, "Title", add_label);
    ui_pop_page(opener.page.content());
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(opener.left, 1);
    EXPECT_TRUE(opener.page.content() == nullptr);
}

/* What `left` throws may not reach LVGL, which called. */
TEST(sub_page_survives_a_left_without_memory)
{
    AppPage app;
    SubPage page([] { throw std::bad_alloc(); });
    page.open(app.button, "Title", add_label);
    go_back();
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
    EXPECT_TRUE(page.open(app.button, "Title", add_label));
}
#endif /* LVGL_HOST_TEST */
