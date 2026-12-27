#if defined(LVGL_HOST_TEST)
/**
 * @file  focus_lost_test.cpp
 * @brief A widget hears that it lost the focus because a SubPage opens or closes, and its handler takes the widget itself
 *        away: deletes it, or closes or destroys what it is on. lv_group_remove_all_objs() reads the focused widget once
 *        more after telling it. Only on boards with an encoder or keys.
 */
#include "app_page.h"
#include "tools/host_test.h"
#include "ui_kit/page_slide.h"
#include "ui_kit/sub_page.h"

#include <functional>
#include <memory>
#include <utility>

namespace {

struct Editor {
    AppPage &app;
    std::unique_ptr<SubPage> page = std::make_unique<SubPage>();
    std::function<void()> focus_lost;

    explicit Editor(AppPage &on) : app(on) {}
    /* A page with a field that has the focus. */
    void open() { open(app.button); }
    void open(lv_obj_t *from)
    {
        page->open(from, "Editor", [this](lv_obj_t *content) { watch(lv_textarea_create(content)); });
        app.screen.run(SLIDE_MS);
    }
    void watch(lv_obj_t *field)
    {
        lv_group_focus_obj(field);
        lv_obj_add_event_cb(field, [](lv_event_t *event) {
            const std::function<void()> then = std::exchange(static_cast<Editor *>(lv_event_get_user_data(event))->focus_lost, nullptr);
            if (then) then();
        }, LV_EVENT_DEFOCUSED, this);
    }
};

void add_button(lv_obj_t *content) { lv_button_create(content); }

void ends_well(AppPage &app)
{
    app.screen.run(2 * SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
    EXPECT_TRUE(lv_obj_get_group(app.button) == app.screen.group && lv_group_get_focused(app.screen.group));
}

}   // namespace

TEST(focus_lost_by_close_destroys_the_page)
{
    AppPage app;
    Editor editor(app);
    editor.open();
    editor.focus_lost = [&] { editor.page.reset(); };
    editor.page->close();
    ends_well(app);
}

TEST(focus_lost_by_close_closes_the_page)
{
    AppPage app;
    Editor editor(app);
    editor.open();
    editor.focus_lost = [&] { editor.page->close(); };
    editor.page->close();
    ends_well(app);
}

TEST(focus_lost_by_close_deletes_the_field)
{
    AppPage app;
    Editor editor(app);
    editor.open();
    lv_obj_t *const content = editor.page->content();
    editor.focus_lost = [content] { lv_obj_clean(content); };
    editor.page->close();
    ends_well(app);
}

TEST(focus_lost_by_a_page_that_opens_over_it_destroys_the_page)
{
    AppPage app;
    Editor editor(app);
    editor.open();
    editor.focus_lost = [&] { editor.page.reset(); };
    SubPage over;
    EXPECT_TRUE(over.open(editor.page->content(), "Over", add_button));
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 1u);
    over.close();
    ends_well(app);
}

TEST(focus_lost_by_a_page_that_opens_over_it_closes_the_page)
{
    AppPage app;
    Editor editor(app);
    editor.open();
    editor.focus_lost = [&] { editor.page->close(); };
    SubPage over;
    EXPECT_TRUE(over.open(editor.page->content(), "Over", add_button));
    app.screen.run(SLIDE_MS);
    over.close();
    ends_well(app);
}

/* A row of the app's page, as one that is edited in place. */
TEST(focus_lost_by_a_page_that_opens_deletes_the_field_on_the_page_of_the_app)
{
    AppPage app;
    Editor editor(app);
    lv_obj_t *const field = lv_textarea_create(app.content);
    editor.watch(field);
    editor.focus_lost = [field] { lv_obj_delete(field); };
    SubPage over;
    EXPECT_TRUE(over.open(app.button, "Over", add_button));
    app.screen.run(SLIDE_MS);
    over.close();
    ends_well(app);
}

/* The lowest of three, which takes the one in the middle along. Both still slide away then. */
TEST(focus_lost_by_close_closes_a_page_further_down)
{
    AppPage app;
    SubPage lowest, middle;
    Editor editor(app);
    lowest.open(app.button, "Lowest", add_button);
    middle.open(lowest.content(), "Middle", add_button);
    editor.open(middle.content());
    editor.focus_lost = [&] { lowest.close(); };
    editor.page->close();
    for (uint32_t i = 0; lv_obj_t *widget = lv_group_get_obj_by_index(app.screen.group, i); i++) {
        EXPECT_TRUE(ui_page_of(widget) == app.page());
    }
    EXPECT_TRUE(lv_group_get_focused(app.screen.group));
    ends_well(app);
}

/* Neither when the page opens nor when it closes. */
TEST(focus_lost_to_a_page_cannot_be_taken_again_at_once)
{
    AppPage app;
    SubPage page;
    const auto take_it_again = [](lv_event_t *event) { lv_group_focus_obj(lv_event_get_target_obj(event)); };
    lv_group_focus_obj(app.other_button);
    lv_obj_add_event_cb(app.other_button, take_it_again, LV_EVENT_DEFOCUSED, nullptr);
    lv_obj_t *button = nullptr;
    EXPECT_TRUE(page.open(app.button, "Title", [&](lv_obj_t *content) { button = lv_button_create(content); }));
    lv_group_focus_obj(button);
    lv_obj_add_event_cb(button, take_it_again, LV_EVENT_DEFOCUSED, nullptr);
    EXPECT_TRUE(lv_group_get_focused(app.screen.group) == button);
    page.close();
    EXPECT_TRUE(lv_group_get_focused(app.screen.group) == app.other_button);
    ends_well(app);
}

TEST(focus_that_an_app_holds_still_stays_so_when_a_page_opens)
{
    AppPage app;
    SubPage page;
    lv_group_focus_freeze(app.screen.group, true);
    EXPECT_TRUE(page.open(app.button, "Title", add_button));
    EXPECT_TRUE(lv_group_get_focused(app.screen.group) == nullptr);
    lv_group_focus_freeze(app.screen.group, false);
}
#endif /* LVGL_HOST_TEST */
