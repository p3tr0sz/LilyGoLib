#if defined(LVGL_HOST_TEST)
/**
 * @file  sub_page_taken_below_test.cpp
 * @brief `left` takes the page below away, also while LVGL deletes its own page. LVGL would never come back from deleting
 *        a widget around one it is just deleting. Every way the page can go, everything `left` can do, and everything
 *        that can come right after it.
 */
#include "app_page.h"
#include "tools/host_test.h"
#include "ui_kit/page.h"
#include "ui_kit/page_slide.h"
#include "ui_kit/sub_page.h"
#include "ui_kit/widget_life.h"

#include <memory>
#include <new>
#include <string>

namespace {

enum How { kBuildFails, kSomebodyDeletes, kOldPageGoes, HOWS };
enum What { kClose, kDestroy, kCloseAndDestroy, WHATS };
enum Then { kWait, kAppCloses, kOpenAgain, kUpperGoes, THENS };

void add_button(lv_obj_t *content) { lv_button_create(content); }

struct Owner {
    std::string &heard;
    std::unique_ptr<std::string> name;
    SubPage page{ [this] { heard += *name; } };
    Owner(std::string &all, const char *called) : heard(all), name(std::make_unique<std::string>(called)) {}
};

void play(How how, What what, Then then, bool is_sliding)
{
    AppPage app;
    std::string heard;
    lv_group_focus_obj(app.other_button);
    auto lowest = std::make_unique<Owner>(heard, "1"), lower = std::make_unique<Owner>(heard, "2");
    auto upper = std::make_unique<SubPage>([&] {
        heard += "u";
        if (what != kDestroy) lower->page.close();
        if (what != kClose) lower.reset();
    });
    lowest->page.open(app.button, "Lowest", add_button);
    lower->page.open(lowest->page.content(), "Lower", add_button);
    if (!is_sliding) app.screen.run(SLIDE_MS);
    if (how == kBuildFails) {
        EXPECT_FALSE(upper->open(lower->page.content(), "Upper", [](lv_obj_t *content) {
            lv_button_create(content);
            throw std::bad_alloc();
        }));
    } else if (how == kSomebodyDeletes) {
        EXPECT_TRUE(upper->open(lower->page.content(), "Upper", add_button));
        if (!is_sliding) app.screen.run(SLIDE_MS);
        lv_obj_delete(ui_page_of(upper->content()));
    } else {
        lv_obj_t *old_content = ui_push_page(lower->page.content(), "Old");
        EXPECT_TRUE(upper->open(old_content, "Upper", add_button));
        if (!is_sliding) app.screen.run(SLIDE_MS);
        lv_obj_delete(ui_page_of(old_content));
    }
    EXPECT_EQ(heard, what == kDestroy ? "u" : "u2");
    EXPECT_TRUE(!upper->content() && (what == kClose) == (lower != nullptr) && lowest->page.content());
    lv_obj_t *const top = lv_group_get_focused(app.screen.group);
    EXPECT_TRUE(top && ui_page_of(top) == ui_page_of(lowest->page.content()));

    if (then == kAppCloses) {
        app.close([&] {
            lower.reset();
            upper.reset();
            lowest.reset();
        });
        EXPECT_EQ(heard, what == kDestroy ? "u" : "u2");
        return;
    }
    if (then == kUpperGoes) upper.reset();
    if (then == kOpenAgain) {
        SubPage &again = lower ? lower->page : *upper;
        EXPECT_TRUE(again.open(lowest->page.content(), "Again", add_button));
        app.screen.run(SLIDE_MS);
        EXPECT_TRUE(again.content() && ui_exists(again.content()));
        EXPECT_EQ(lv_obj_get_child_count(ui_page_of(lowest->page.content())), 4u);         /* bar, line, content, that page */
        lower.reset();
        upper.reset();
    }
    app.screen.run(2 * SLIDE_MS);
    EXPECT_EQ(lv_obj_get_child_count(ui_page_of(lowest->page.content())), 3u);
    lowest->page.close();
    EXPECT_TRUE(lv_group_get_focused(app.screen.group) == app.other_button);
    app.screen.run(2 * SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
}

void play_all(How how)
{
    for (int what = 0; what < WHATS; what++)
        for (int then = 0; then < THENS; then++)
            for (const bool is_sliding : { false, true }) {
                const int before = host_test_failures();
                play(how, What(what), Then(then), is_sliding);
                if (host_test_failures() != before) printf("       how %d, what %d, then %d, sliding %d\n", how, what, then, is_sliding);
            }
}

}   // namespace

TEST(sub_page_taken_below_after_a_failed_build) { play_all(kBuildFails); }
TEST(sub_page_taken_below_after_somebody_deleted_the_page) { play_all(kSomebodyDeletes); }
TEST(sub_page_taken_below_after_a_page_of_the_old_kind_between_them_was_deleted) { play_all(kOldPageGoes); }

/* The app closes while a `left` runs that took the page below away. Nobody hears anything more. */
TEST(sub_page_taken_below_and_the_app_closes_in_the_same_left)
{
    for (int what = 0; what < WHATS; what++) {
        AppPage app;
        std::string heard;
        auto lowest = std::make_unique<Owner>(heard, "1"), lower = std::make_unique<Owner>(heard, "2");
        auto upper = std::make_unique<SubPage>();
        upper = std::make_unique<SubPage>([&] {
            heard += "u";
            if (what != kDestroy) lower->page.close();
            if (what != kClose) lower.reset();
            app.close([&] {
                lower.reset();
                upper.reset();
                lowest.reset();
            });
        });
        lowest->page.open(app.button, "Lowest", add_button);
        lower->page.open(lowest->page.content(), "Lower", add_button);
        upper->open(lower->page.content(), "Upper", add_button);
        app.screen.run(SLIDE_MS);
        lowest->page.close();
        EXPECT_EQ(heard, "u");          /* the two below wait to hear it, when the app closes */
        EXPECT_TRUE(!upper && !lower && !lowest);
    }
}

/* What an app has on its page hears LV_EVENT_DELETE while its object is there, or not at all. */
TEST(sub_page_taken_below_widgets_do_not_call_an_object_that_is_gone)
{
    struct WithListener {
        std::unique_ptr<std::string> name = std::make_unique<std::string>("lower");
        SubPage page;
        void open(lv_obj_t *from)
        {
            page.open(from, "Lower", [this](lv_obj_t *content) {
                lv_obj_add_event_cb(lv_button_create(content), [](lv_event_t *event) {
                    static_cast<WithListener *>(lv_event_get_user_data(event))->deleted++;
                }, LV_EVENT_DELETE, this);
            });
        }
        int deleted = 0;
    };
    AppPage app;
    auto lower = std::make_unique<WithListener>();
    SubPage upper([&] { lower.reset(); });
    lower->open(app.button);
    EXPECT_FALSE(upper.open(lower->page.content(), "Upper", [](lv_obj_t *) { throw std::bad_alloc(); }));
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
}
#endif /* LVGL_HOST_TEST */
