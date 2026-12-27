#if defined(LVGL_HOST_TEST)
/**
 * @file  wheel_page_test.cpp
 * @brief WheelPage: picking a time by finger and with an encoder, and what happens when the owner or the memory goes.
 */
#include "app_on_page.h"
#include "app_page.h"
#include "core/memory/tests/allocation_control.h"
#include "tools/host_test.h"
#include "ui_kit/page_slide.h"
#include "ui_kit/wheel_page.h"

#include <functional>

namespace {

struct Clock {
    std::string heard;
    std::function<void()> then = [this] { page.close(); };
    WheelPage page{ [this] {
        heard += " " + std::to_string(page.value(0)) + ":" + std::to_string(page.value(1));
        then();
    } };

    bool open(AppPage &app)
    {
        const bool is_open = page.open(app.button, "Set time", LV_SYMBOL_OK,
                                       { Wheel::of_numbers(0, 24, 7, 130), Wheel::of_numbers(0, 60, 30, 130) },
                                       BetweenWheels::Colon);
        app.screen.run(SLIDE_MS);
        return is_open;
    }
};

lv_obj_t *page_on_top(AppPage &app) { return lv_obj_get_child(app.page(), -1); }
lv_obj_t *pill_of(AppPage &app) { return lv_obj_get_parent(find_text(page_on_top(app), LV_SYMBOL_OK)); }
lv_obj_t *wheel_of(AppPage &app, int32_t number)
{
    lv_obj_t *const row = lv_obj_get_parent(find_widget(page_on_top(app), &lv_roller_class));
    return lv_obj_get_child_by_type(row, number, &lv_roller_class);
}

void press(AppPage &app, lv_obj_t *widget)
{
    lv_area_t area;
    lv_obj_get_coords(widget, &area);
    app.screen.press(app.screen.finger, (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2);
}
void tap(AppPage &app, lv_obj_t *widget)
{
    press(app, widget);
    app.screen.lift(app.screen.finger);
}

}   // namespace

TEST(wheel_page_gives_what_its_wheels_show_when_the_pill_is_tapped)
{
    AppPage app;
    Clock clock;
    EXPECT_TRUE(clock.open(app));
    EXPECT_TRUE(clock.page.is_open());
    EXPECT_TRUE(find_text(page_on_top(app), ":") != nullptr);
    press(app, wheel_of(app, 0));
    app.screen.slide(app.screen.finger, 0, 60, 200);
    app.screen.lift(app.screen.finger);
    app.screen.run(1000);
    EXPECT_EQ(clock.heard, "");
    const std::string turned = " " + std::to_string(clock.page.value(0)) + ":30";
    EXPECT_TRUE(clock.page.value(0) < 7);
    tap(app, pill_of(app));
    EXPECT_EQ(clock.heard, turned);
    EXPECT_FALSE(clock.page.is_open());
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
}

TEST(wheel_page_is_worked_with_an_encoder_alone)
{
    AppPage app;
    Clock clock;
    clock.open(app);
    lv_group_t *const group = app.screen.group;
    lv_obj_t *const targets[] = { wheel_of(app, 0), wheel_of(app, 1), pill_of(app) };
    for (lv_obj_t *target : targets) {
        for (uint32_t i = 0; lv_group_get_focused(group) != target && i < lv_group_get_obj_count(group); i++) {
            lv_group_focus_next(group);
        }
        EXPECT_TRUE(lv_group_get_focused(group) == target);
        app.screen.press(app.screen.encoder);
        app.screen.lift(app.screen.encoder);
        if (target == targets[2]) break;
        EXPECT_TRUE(lv_group_get_editing(group));
        lv_group_send_data(group, LV_KEY_RIGHT);
        app.screen.press(app.screen.encoder);
        app.screen.lift(app.screen.encoder);
        EXPECT_FALSE(lv_group_get_editing(group));
    }
    EXPECT_EQ(clock.heard, " 8:31");
}

TEST(wheel_page_that_is_left_changes_nothing)
{
    AppPage app;
    Clock clock;
    clock.open(app);
    lv_obj_t *const pill = pill_of(app);
    go_back();
    EXPECT_FALSE(clock.page.is_open());
    EXPECT_EQ(clock.page.value(0), 0);
    lv_obj_send_event(pill, LV_EVENT_CLICKED, nullptr);     /* by a key, while it slides away */
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(clock.heard, "");
}

TEST(wheel_page_stays_when_its_owner_refuses_the_values)
{
    AppPage app;
    Clock clock;
    clock.then = [] {};
    clock.open(app);
    tap(app, pill_of(app));
    EXPECT_TRUE(clock.page.is_open());
    clock.then = [] { throw std::bad_alloc(); };
    tap(app, pill_of(app));
    EXPECT_TRUE(clock.page.is_open());
    EXPECT_TRUE(find_text(lv_layer_top(), "Not enough memory") != nullptr);
    EXPECT_EQ(clock.heard, " 7:30 7:30");
    EXPECT_EQ(clock.page.value(2), 0);
}

TEST(wheel_page_may_destroy_its_owner_with_the_values)
{
    AppPage app;
    auto clock = std::make_unique<Clock>();
    clock->then = [&] { clock.reset(); };
    clock->open(app);
    tap(app, pill_of(app));
    EXPECT_TRUE(!clock);
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
}

TEST(wheel_page_goes_with_the_app_while_a_wheel_turns)
{
    AppPage app;
    auto clock = std::make_unique<Clock>();
    clock->open(app);
    press(app, wheel_of(app, 0));
    app.screen.slide(app.screen.finger, 0, 60, 100);
    app.close([&] { clock.reset(); });
    app.screen.lift(app.screen.finger);
    EXPECT_TRUE(!clock);
}

/* The page below goes first, as sub_page.h asks for, and takes this one with it. */
TEST(wheel_page_on_a_sub_page_is_not_open_once_that_is_gone)
{
    AppPage app;
    Clock clock;
    auto list = std::make_unique<SubPage>([] {});
    list->open(app.button, "List", [](lv_obj_t *) {});
    app.screen.run(SLIDE_MS);
    clock.page.open(list->content(), "Set time", LV_SYMBOL_OK, { Wheel::of_numbers(0, 24, 7, 130) });
    app.screen.run(SLIDE_MS);
    app.close([&] {
        list.reset();
        EXPECT_FALSE(clock.page.is_open());
    });
}

TEST(wheel_page_fits_its_room_and_leaves_nothing_whenever_new_gets_no_memory)
{
    AppPage app;
    app.screen.run(3000);
    Clock clock;
    {
        LvglShortage plenty;
        plenty.allow(SIZE_MAX / 2);
        clock.open(app);
        EXPECT_TRUE(plenty.most_held() < SubPage::ROOM / 2);
    }
    clock.page.close();
    app.screen.run(SLIDE_MS);
    size_t enough = 0;
    for (; enough < 100; enough++) {
        bool is_open;
        {
            const NoMemory after(enough);
            is_open = clock.page.open(app.button, "Set time", LV_SYMBOL_OK, { Wheel::of_numbers(0, 24, 7, 130) });
        }
        EXPECT_EQ(is_open, clock.page.is_open());
        if (is_open) break;
        EXPECT_EQ(app.pages_over(), 0u);
        app.screen.run(3000);
    }
    EXPECT_TRUE(enough > 0 && enough < 100);
}
#endif /* LVGL_HOST_TEST */
