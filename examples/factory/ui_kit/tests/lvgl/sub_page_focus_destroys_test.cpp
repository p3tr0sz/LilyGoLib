#if defined(LVGL_HOST_TEST)
/**
 * @file  sub_page_focus_destroys_test.cpp
 * @brief A widget on the page below destroys the owner of a SubPage when it loses the focus to that page, or gets it back:
 *        in the middle of open(), of close(), and while somebody else deletes the page.
 */
#include "app_page.h"
#include "ticking_page.h"
#include "tools/host_test.h"
#include "ui_kit/page_slide.h"

namespace {

struct FocusDestroys {
    AppPage app;
    std::string heard;
    std::unique_ptr<TickingPage> owner = std::make_unique<TickingPage>("p", heard);

    FocusDestroys() { lv_group_focus_obj(app.other_button); }

    void destroy_owner_on(lv_event_code_t code)
    {
        lv_obj_add_event_cb(app.other_button, [](lv_event_t *event) {
            static_cast<FocusDestroys *>(lv_event_get_user_data(event))->owner.reset();
        }, code, this);
    }

    void open_and_destroy_on_return()
    {
        EXPECT_TRUE(owner->open(app.button));
        app.screen.run(SLIDE_MS);
        destroy_owner_on(LV_EVENT_FOCUSED);
    }

    /* Nothing of it is left, and another page is opened and left as ever. */
    void expect_gone()
    {
        EXPECT_TRUE(!owner);
        app.screen.run(SLIDE_MS);
        EXPECT_EQ(app.pages_over(), 0u);
        EXPECT_EQ(heard, "");
        TickingPage next("n", heard);
        EXPECT_TRUE(next.open(app.button));
        next.page.close();
        EXPECT_EQ(heard, "n");
        app.screen.run(SLIDE_MS);
        EXPECT_EQ(app.pages_over(), 0u);
        EXPECT_TRUE(lv_obj_get_group(app.button) == app.screen.group);
    }
};

}   // namespace

TEST(sub_page_whose_owner_goes_as_the_focus_is_taken_does_not_open)
{
    FocusDestroys scene;
    scene.destroy_owner_on(LV_EVENT_DEFOCUSED);
    EXPECT_FALSE(scene.owner->open(scene.app.button));
    scene.expect_gone();
}

TEST(sub_page_whose_owner_goes_as_the_focus_comes_back_is_closed)
{
    FocusDestroys scene;
    scene.open_and_destroy_on_return();
    scene.owner->page.close();
    scene.expect_gone();
}

TEST(sub_page_whose_owner_goes_as_the_focus_comes_back_is_not_replaced)
{
    FocusDestroys scene;
    scene.open_and_destroy_on_return();
    EXPECT_FALSE(scene.owner->open(scene.app.button));
    scene.expect_gone();
}

TEST(sub_page_whose_owner_goes_as_somebody_deletes_the_page)
{
    FocusDestroys scene;
    scene.open_and_destroy_on_return();
    lv_obj_delete(ui_page_of(scene.owner->page.content()));
    scene.expect_gone();
}
#endif /* LVGL_HOST_TEST */
