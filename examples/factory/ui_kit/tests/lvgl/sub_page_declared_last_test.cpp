#if defined(LVGL_HOST_TEST)
/**
 * @file  sub_page_declared_last_test.cpp
 * @brief The owner of an open SubPage is destroyed while the app goes on. The focus moves then, and widgets that hear it
 *        still find all of the owner, as the SubPages are its last members and go first (ui_kit/sub_page.h).
 */
#include "app_page.h"
#include "tools/host_test.h"
#include "ui_kit/sub_page.h"

#include <memory>
#include <string>

namespace {

struct Owner {
    int &heard;
    std::unique_ptr<std::string> text = std::make_unique<std::string>("what the person typed");
    SubPage list;
    SubPage item;           /* opens over list */

    explicit Owner(int &counts) : heard(counts) {}
    void open_with_field(SubPage &page, lv_obj_t *from, lv_event_code_t hears)
    {
        page.open(from, "Title", [&](lv_obj_t *content) {
            lv_obj_t *field = lv_textarea_create(content);
            lv_group_focus_obj(field);
            lv_obj_add_event_cb(field, [](lv_event_t *event) {
                Owner &owner = *static_cast<Owner *>(lv_event_get_user_data(event));
                owner.heard++;
                owner.text->append("!");
            }, hears, this);
        });
    }
};

}   // namespace

TEST(sub_page_goes_with_its_owner_and_its_field_loses_the_focus)
{
    int heard = 0;
    AppPage app;
    auto owner = std::make_unique<Owner>(heard);
    owner->open_with_field(owner->list, app.button, LV_EVENT_DEFOCUSED);
    app.screen.run(SLIDE_MS);
    heard = 0;
    owner.reset();
    EXPECT_EQ(heard, 1);
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
}

TEST(sub_page_goes_with_its_owner_and_a_field_below_it_gets_the_focus)
{
    int heard = 0;
    AppPage app;
    auto owner = std::make_unique<Owner>(heard);
    owner->open_with_field(owner->list, app.button, LV_EVENT_FOCUSED);
    owner->item.open(owner->list.content(), "Item", [](lv_obj_t *content) { lv_button_create(content); });
    app.screen.run(SLIDE_MS);
    heard = 0;
    owner.reset();
    EXPECT_EQ(heard, 1);
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
}
#endif /* LVGL_HOST_TEST */
