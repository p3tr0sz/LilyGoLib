#if defined(LVGL_HOST_TEST)
/**
 * @file  focus_given_back_test.cpp
 * @brief After a SubPage the focus is where it was: only that widget hears of it, whatever went wrong or was deleted
 *        in between.
 */
#include "app_page.h"
#include "core/memory/tests/allocation_control.h"
#include "tools/host_test.h"
#include "ui_kit/sub_page.h"

#include <utility>
#include <vector>

namespace {

lv_obj_t *focused(const AppPage &app) { return lv_group_get_focused(app.screen.group); }
void add_button(lv_obj_t *content) { lv_button_create(content); }

/* All in the group, the back button of the page too, which is the first. */
void count_focus_of_all(const AppPage &app, std::vector<lv_obj_t *> &heard)
{
    for (uint32_t i = 0; lv_obj_t *widget = lv_group_get_obj_by_index(app.screen.group, i); i++) {
        lv_obj_add_event_cb(widget, [](lv_event_t *event) {
            static_cast<std::vector<lv_obj_t *> *>(lv_event_get_user_data(event))->push_back(lv_event_get_target_obj(event));
        }, LV_EVENT_FOCUSED, &heard);
    }
}

bool is_reached(const AppPage &app, lv_obj_t *widget) { return lv_obj_get_group(widget) == app.screen.group; }

struct BoardWithoutTouch {
    BoardWithoutTouch() { s_has_touch = false; }
    ~BoardWithoutTouch() { s_has_touch = true; }
};

}   // namespace

/* Without touch the back button is shown, and it is the first one LVGL gives the focus to. */
TEST(only_the_widget_that_had_the_focus_hears_that_it_has_it_again)
{
    const BoardWithoutTouch pager;
    std::vector<lv_obj_t *> heard;
    AppPage app;
    SubPage page;
    lv_group_focus_obj(app.other_button);
    count_focus_of_all(app, heard);
    page.open(app.button, "Title", add_button);
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(heard.size(), 0u);
    page.close();
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(heard.size(), 1u);
    EXPECT_TRUE(!heard.empty() && heard.back() == app.other_button);
}

/* The encoder was changing a value on the page that goes. */
TEST(encoder_moves_the_focus_after_a_page_that_went_while_it_changed_a_value)
{
    AppPage app;
    SubPage page;
    page.open(app.button, "Title", [](lv_obj_t *content) { lv_group_focus_obj(lv_slider_create(content)); });
    app.screen.run(SLIDE_MS);
    lv_group_set_editing(app.screen.group, true);
    page.close();
    EXPECT_FALSE(lv_group_get_editing(app.screen.group));
}

TEST(encoder_changes_no_value_after_a_page_over_one_with_nothing_to_reach)
{
    AppPage app;
    SubPage page;
    lv_group_remove_all_objs(app.screen.group);
    page.open(app.content, "Title", [](lv_obj_t *content) { lv_group_focus_obj(lv_slider_create(content)); });
    lv_group_set_editing(app.screen.group, true);
    page.close();
    EXPECT_FALSE(lv_group_get_editing(app.screen.group));
}

TEST(focus_comes_back_when_the_page_deleted_a_widget_as_it_came)
{
    AppPage app;
    SubPage page;
    lv_group_focus_obj(app.other_button);
    lv_obj_add_event_cb(app.other_button, [](lv_event_t *event) {
        lv_obj_t *&button = static_cast<AppPage *>(lv_event_get_user_data(event))->button;
        if (button) lv_obj_delete(std::exchange(button, nullptr));
    }, LV_EVENT_DEFOCUSED, &app);
    EXPECT_TRUE(page.open(app.button, "Title", add_button));
    app.screen.run(SLIDE_MS);
    page.close();
    app.screen.run(SLIDE_MS);
    EXPECT_TRUE(focused(app) == app.other_button);
}

/* Whichever piece is refused. */
TEST(focus_is_back_after_a_page_that_got_no_memory)
{
    int refused = 0;
    for (size_t after = 0; after < 60; after++) {
        AppPage app;
        SubPage page;
        lv_group_focus_obj(app.other_button);
        bool is_open;
        {
            NoMemory none(after);
            is_open = page.open(app.button, "A title that is longer than what fits into a string itself", add_button);
        }
        if (is_open) break;
        refused++;
        EXPECT_TRUE(focused(app) == app.other_button && is_reached(app, app.button));
    }
    EXPECT_TRUE(refused > 2);
}
#endif /* LVGL_HOST_TEST */
