#if defined(LVGL_HOST_TEST)
/**
 * @file  focus_of_new_rows_test.cpp
 * @brief A list on the page below that gets rows while SubPages are open, as one does during a scan: the encoder and the
 *        keys reach the new rows, too, once the page they are on is on top again.
 */
#include "app_page.h"
#include "tools/host_test.h"
#include "ui_kit/sub_page.h"

static void add_button(lv_obj_t *content) { lv_button_create(content); }

/* Turning the encoder once around comes to it. */
static bool is_reached(const AppPage &app, lv_obj_t *widget)
{
    for (uint32_t i = 0; i < lv_group_get_obj_count(app.screen.group); i++) {
        if (lv_group_get_focused(app.screen.group) == widget) return true;
        lv_group_focus_next(app.screen.group);
    }
    return false;
}

static lv_obj_t *add_row(const AppPage &app) { return lv_button_create(app.content); }

TEST(row_made_below_an_open_page_is_reached_after_it)
{
    AppPage app;
    SubPage page;
    lv_group_focus_obj(app.other_button);
    page.open(app.button, "Title", add_button);
    app.screen.run(SLIDE_MS);
    lv_obj_t *row = add_row(app);
    lv_obj_delete(app.button);                              /* the list was drawn again */
    page.close();
    EXPECT_TRUE(lv_group_get_focused(app.screen.group) == app.other_button);
    EXPECT_TRUE(is_reached(app, row) && is_reached(app, app.other_button));
    app.screen.run(SLIDE_MS);
    EXPECT_TRUE(is_reached(app, row));
}

TEST(row_made_below_two_nested_pages_is_reached_after_both)
{
    for (const bool is_lower_closed : { false, true }) {
        AppPage app;
        SubPage lower, upper;
        lower.open(app.button, "Lower", add_button);
        lv_obj_t *first = add_row(app);
        upper.open(lower.content(), "Upper", add_button);
        lv_obj_t *second = add_row(app), *on_lower = lv_button_create(lower.content());
        if (!is_lower_closed) {
            upper.close();
            EXPECT_TRUE(is_reached(app, on_lower));
        }
        lower.close();
        EXPECT_TRUE(is_reached(app, first) && is_reached(app, second) && is_reached(app, app.button));
        EXPECT_FALSE(is_reached(app, on_lower));
        app.screen.run(SLIDE_MS);
    }
}

/* The lower one goes from under the other, which had parked the row with the widgets of the lower one. */
TEST(row_made_below_two_pages_side_by_side_is_reached_after_both)
{
    AppPage app;
    SubPage first, second;
    first.open(app.button, "First", add_button);
    lv_obj_t *row = add_row(app);
    second.open(app.button, "Second", add_button);
    first.close();
    app.screen.run(SLIDE_MS);
    second.close();
    EXPECT_TRUE(is_reached(app, row) && is_reached(app, app.other_button));
}

TEST(row_made_below_is_reached_after_a_page_that_somebody_deletes_or_that_could_not_be_built)
{
    AppPage app;
    SubPage page;
    page.open(app.button, "Title", add_button);
    app.screen.run(SLIDE_MS);
    lv_obj_t *first = add_row(app), *second = nullptr;
    lv_obj_delete(static_cast<lv_obj_t *>(lv_obj_get_user_data(page.content())));
    EXPECT_TRUE(is_reached(app, first));
    page.open(app.button, "Title", [&](lv_obj_t *) {
        second = add_row(app);
        throw std::bad_alloc();
    });
    EXPECT_TRUE(is_reached(app, first) && is_reached(app, second));
}
#endif /* LVGL_HOST_TEST */
