#if defined(LVGL_HOST_TEST)
/**
 * @file  dark_and_closed_test.cpp
 * @brief The page left in the middle of something: by a display that goes dark, by going back, and without memory.
 */
#include "open_sd_card.h"
#include "tools/host_test.h"
#include "ui_kit/tests/lvgl/lvgl_memory.h"

using namespace sd_card;

static void start_mount(OpenSdCard &open)
{
    open.app.tap("Mount card");
    while (open.card.tries.size() < 2) open.app.run(10);
}

static void start_test(OpenSdCard &open)
{
    open.app.run(100);
    open.app.tap("Test speed");
    while (open.card.file.writes < 2) open.app.run(10);
}

TEST(sd_card_page_goes_on_with_a_mount_in_the_dark)
{
    OpenDead open;
    start_mount(open);
    const std::string before = open.app.value("Card");
    open.app.power->screen_off();
    open.app.run(ENOUGH_MS);
    EXPECT_EQ(open.card.tries.size(), 4u);
    EXPECT_EQ(open.card.mounts_under_way, 0);               /* or the web server could not mount until the light is back */
    EXPECT_EQ(open.app.value("Card"), before);
    open.app.power->screen_on();
    EXPECT_EQ(open.app.value("Card"), "Mount failed");
}

TEST(sd_card_page_goes_on_with_a_test_in_the_dark)
{
    OpenMounted open;
    start_test(open);
    open.app.power->screen_off();
    open.app.run(ENOUGH_MS);
    EXPECT_FALSE(open.card.file.is_on_card);
    EXPECT_EQ(open.app.value("Status"), "Testing...");
    open.app.power->screen_on();
    EXPECT_EQ(open.app.value("Status"), "Done");
}

TEST(sd_card_page_does_not_look_in_the_dark_and_at_once_when_the_light_is_back)
{
    OpenMounted open;
    open.app.run(100);
    open.app.power->screen_off();
    open.app.power->screen_off();
    const int looks = open.card.looks;
    open.app.run(5 * LOOK_MS);
    EXPECT_EQ(open.card.looks, looks);
    open.card.free_bytes = uint64_t{ 1024 } * 1024 * 1024;  /* the desktop wrote meanwhile */
    open.app.power->screen_on();
    open.app.run(100);
    EXPECT_EQ(open.app.value("Free"), "1.0 GB");
    open.app.power->screen_off();
    open.card.is_in = false;
    open.app.power->screen_on();
    EXPECT_EQ(open.app.value("Card"), "No card");
    const int again = open.card.looks;
    open.app.run(5 * LOOK_MS);
    EXPECT_TRUE(open.card.looks >= again + 5);
}

TEST(sd_card_page_that_is_left_ends_what_goes_on)
{
    FakeCard dead = a_dead_card();
    {
        OpenPage app(dead);
        app.tap("Mount card");
        EXPECT_EQ(dead.mounts_under_way, 1);
    }
    EXPECT_EQ(dead.mounts_under_way, 0);
    EXPECT_FALSE(dead.has_failed);
    const size_t tries = dead.tries.size();
    ScriptedScreen::get().run(ENOUGH_MS);
    EXPECT_EQ(dead.tries.size(), tries);

    FakeCard card = a_mounted_card();
    {
        OpenPage app(card);
        app.run(100);
        app.tap("Test speed");
        while (!card.file.is_on_card) app.run(10);
    }
    EXPECT_FALSE(card.file.is_on_card);
    EXPECT_EQ(card.file.removes, 1);
}

TEST(sd_card_page_closes_properly_from_every_state)
{
    EXPECT_TRUE(closes_properly<OpenSdCard>([](OpenSdCard &) {}));
    EXPECT_TRUE(closes_properly<OpenSdCard>([](OpenSdCard &open) { open.app.tap("Mount card"); }));
    EXPECT_TRUE(closes_properly<OpenDead>([](OpenDead &open) { start_mount(open); }));
    EXPECT_TRUE(closes_properly<OpenDead>([](OpenDead &open) {
        start_mount(open);
        open.app.power->screen_off();
    }));
    EXPECT_TRUE(closes_properly<OpenDead>([](OpenDead &open) {
        start_mount(open);
        open.app.run(ENOUGH_MS);
    }));
    EXPECT_TRUE(closes_properly<OpenMounted>([](OpenMounted &) {}));
    EXPECT_TRUE(closes_properly<OpenMounted>([](OpenMounted &open) { start_test(open); }));
    EXPECT_TRUE(closes_properly<OpenMounted>([](OpenMounted &open) {
        start_test(open);
        open.app.power->screen_off();
    }));
    EXPECT_TRUE(closes_properly<OpenMounted>([](OpenMounted &open) {
        start_test(open);
        open.app.run(ENOUGH_MS);
        open.card.is_in = false;
    }));
}

/* Not with the simulator's LVGL 9.5: it ends the program itself instead of returning nullptr. */
TEST(sd_card_page_without_memory_gives_up_and_goes)
{
    if (lv_version_minor() < 6) {
        printf("       skipped with LVGL 9.%d: a build without memory\n", lv_version_minor());
        return;
    }
    static constexpr auto BUFFERS = declared_buffers(TEST_BLOCK);
    const FakeAppMemory memory(BUFFERS);
    FakeCard card = a_mounted_card();
    lv_obj_t *page = lv_obj_create((ScriptedScreen::get(), lv_screen_active()));
    const LeftBehind before = LeftBehind::now();
    AppInstance app = create_screen(card, fake_clock, memory);
    bool has_thrown = false;
    try {
        LvglShortage nothing_left;
        app.screen->build(page);
    } catch (const std::bad_alloc &) {
        has_thrown = true;
    }
    EXPECT_TRUE(has_thrown);
    app.screen.reset();
    EXPECT_EQ(LeftBehind::now().timers, before.timers);
    lv_obj_delete(page);
}
#endif /* LVGL_HOST_TEST */
