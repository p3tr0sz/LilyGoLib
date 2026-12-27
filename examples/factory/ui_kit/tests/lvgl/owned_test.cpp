#if defined(LVGL_HOST_TEST)
/**
 * @file  owned_test.cpp
 * @brief Timers and widgets that go with their owner. The address checker of the host tests ends a test that uses one
 *        that is gone, or deletes it twice.
 */
#include "app_on_page.h"
#include "app_page.h"
#include "tools/host_test.h"
#include "ui_kit/owned.h"
#include "ui_kit/sub_page.h"

static constexpr uint32_t PERIOD_MS = 100;

struct Ticking {
    int ticks = 0;
    bool gives_up = false;
    OwnedTimer timer;

    void start() { timer = ui_start_timer(tick_cb, PERIOD_MS, this); }

    static void tick_cb(lv_timer_t *timer)
    {
        Ticking &self = *static_cast<Ticking *>(lv_timer_get_user_data(timer));
        self.ticks++;
        if (self.gives_up) self.timer.reset();
    }
};

static uint32_t timers() { return LeftBehind::now().timers; }

TEST(owned_timer_ticks_until_its_owner_is_gone)
{
    ScriptedScreen &screen = ScriptedScreen::get();
    const uint32_t before = timers();
    {
        Ticking ticking;
        ticking.start();
        screen.run(PERIOD_MS * 3 + 50);
        EXPECT_EQ(ticking.ticks, 3);
        EXPECT_EQ(timers(), before + 1);
    }
    EXPECT_EQ(timers(), before);
    screen.run(PERIOD_MS * 3);
}

TEST(owned_timer_moved_to_another_owner_goes_with_that_one)
{
    ScriptedScreen &screen = ScriptedScreen::get();
    const uint32_t before = timers();
    Ticking ticking;
    ticking.start();
    {
        const OwnedTimer other = std::move(ticking.timer);
        EXPECT_TRUE(!ticking.timer);
        screen.run(PERIOD_MS + 50);
        EXPECT_EQ(ticking.ticks, 1);
    }
    EXPECT_EQ(timers(), before);
}

TEST(owned_timer_given_up_twice_is_deleted_once)
{
    ScriptedScreen::get();
    const uint32_t before = timers();
    Ticking ticking;
    ticking.start();
    ticking.timer.reset();
    ticking.timer.reset();
    EXPECT_EQ(timers(), before);
}

TEST(owned_timer_started_again_replaces_the_old_one)
{
    ScriptedScreen &screen = ScriptedScreen::get();
    const uint32_t before = timers();
    Ticking ticking;
    ticking.start();
    ticking.start();
    EXPECT_EQ(timers(), before + 1);
    screen.run(PERIOD_MS + 50);
    EXPECT_EQ(ticking.ticks, 1);
}

TEST(owned_timer_may_be_given_up_in_its_own_callback)
{
    ScriptedScreen &screen = ScriptedScreen::get();
    const uint32_t before = timers();
    Ticking ticking;
    ticking.gives_up = true;
    ticking.start();
    screen.run(PERIOD_MS * 4);
    EXPECT_EQ(ticking.ticks, 1);
    EXPECT_EQ(timers(), before);
}

/* LVGL deletes a timer by itself after its last repeat; the owner would then delete it a second time. */
TEST(owned_timer_with_a_repeat_count_stays_the_owners)
{
    ScriptedScreen &screen = ScriptedScreen::get();
    const uint32_t before = timers();
    {
        Ticking ticking;
        ticking.start();
        lv_timer_set_repeat_count(ticking.timer.get(), 2);
        screen.run(PERIOD_MS * 5);
        EXPECT_EQ(ticking.ticks, 2);
        EXPECT_EQ(timers(), before + 1);
    }
    EXPECT_EQ(timers(), before);
}

TEST(owned_object_goes_with_its_owner_with_all_that_is_on_it)
{
    ScriptedScreen::get();
    const uint32_t before = LeftBehind::now().widgets;
    {
        const OwnedObject shade(ui_made(lv_obj_create(lv_layer_top())));
        lv_label_create(shade.get());
        EXPECT_EQ(LeftBehind::now().widgets, before + 1);
    }
    EXPECT_EQ(LeftBehind::now().widgets, before);
}
TEST(owned_timer_may_be_replaced_in_its_own_callback)
{
    ScriptedScreen &screen = ScriptedScreen::get();
    struct Both { OwnedTimer timer; int first = 0, second = 0; } both;
    both.timer = ui_start_timer([](lv_timer_t *timer) {
        Both &both = *static_cast<Both *>(lv_timer_get_user_data(timer));
        both.first++;
        both.timer = ui_start_timer([](lv_timer_t *next) { static_cast<Both *>(lv_timer_get_user_data(next))->second++; },
                                    PERIOD_MS, &both);
    }, PERIOD_MS, &both);
    screen.run(PERIOD_MS * 4 + 50);
    EXPECT_EQ(both.first, 1);
    EXPECT_EQ(both.second, 3);
}

/* With a page open. */
TEST(owned_timer_may_destroy_its_owner_in_its_callback)
{
    AppPage app;
    struct Owner { std::unique_ptr<Owner> *self; SubPage page; OwnedTimer timer; };
    std::unique_ptr<Owner> owner = std::make_unique<Owner>();
    owner->self = &owner;
    owner->page.open(app.button, "Title", [](lv_obj_t *content) { lv_label_create(content); });
    owner->timer = ui_start_timer([](lv_timer_t *timer) { static_cast<Owner *>(lv_timer_get_user_data(timer))->self->reset(); },
                                  PERIOD_MS, owner.get());
    app.screen.run(PERIOD_MS * 4);
    EXPECT_TRUE(!owner);
    EXPECT_EQ(app.pages_over(), 0u);
}

TEST(owned_object_may_be_given_up_in_its_own_callback)
{
    AppPage app;
    OwnedObject first(lv_button_create(app.content));
    OwnedObject object(std::move(first));
    EXPECT_TRUE(!first && object);
    lv_obj_add_event_cb(object.get(), [](lv_event_t *event) {
        static_cast<OwnedObject *>(lv_event_get_user_data(event))->reset();
    }, LV_EVENT_CLICKED, &object);
    lv_obj_send_event(object.get(), LV_EVENT_CLICKED, nullptr);
    EXPECT_TRUE(!object);
    EXPECT_EQ(lv_obj_get_child_count(app.content), 2u);
}
#endif /* LVGL_HOST_TEST */
