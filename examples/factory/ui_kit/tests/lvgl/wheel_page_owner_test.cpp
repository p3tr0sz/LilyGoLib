#if defined(LVGL_HOST_TEST)
/**
 * @file  wheel_page_owner_test.cpp
 * @brief WheelPage when its owner goes while it still has something to do.
 */
#include "app_on_page.h"
#include "app_page.h"
#include "tools/host_test.h"
#include "ui_kit/page_slide.h"
#include "ui_kit/wheel_page.h"

#include <memory>
#include <string>

static void open_hours(WheelPage &page, AppPage &app)
{
    page.open(app.button, "Hour", LV_SYMBOL_OK, { Wheel::of_numbers(0, 24, 7, 130) });
    app.screen.run(SLIDE_MS);
}

/* What the listener has captured is there until it returns. */
TEST(listener_of_a_wheel_page_may_go_on_after_it_destroyed_the_page)
{
    AppPage app;
    std::string after;
    std::unique_ptr<WheelPage> page;
    const std::string captured(60, 'c');
    page = std::make_unique<WheelPage>([&after, &page, captured] {
        page.reset();
        after = captured;
    });
    open_hours(*page, app);
    lv_obj_send_event(lv_obj_get_parent(find_text(app.page(), LV_SYMBOL_OK)), LV_EVENT_CLICKED, nullptr);
    EXPECT_EQ(after, captured);
}

TEST(owner_of_a_wheel_page_may_go_while_the_page_slides_away)
{
    AppPage app;
    auto page = std::make_unique<WheelPage>([] {});
    open_hours(*page, app);
    go_back();
    page.reset();
    app.screen.run(1000);
    EXPECT_EQ(app.pages_over(), 0u);
}

/* The page has slid away and LVGL deletes it, first its bar and then the wheels. */
TEST(owner_of_a_wheel_page_may_go_while_lvgl_deletes_the_page)
{
    AppPage app;
    auto page = std::make_unique<WheelPage>([] {});
    open_hours(*page, app);
    lv_obj_add_event_cb(last_back_button(), [](lv_event_t *event) {
        static_cast<std::unique_ptr<WheelPage> *>(lv_event_get_user_data(event))->reset();
    }, LV_EVENT_DELETE, &page);
    go_back();
    app.screen.run(1000);
    EXPECT_TRUE(page == nullptr);
    EXPECT_EQ(app.pages_over(), 0u);
}
#endif /* LVGL_HOST_TEST */
