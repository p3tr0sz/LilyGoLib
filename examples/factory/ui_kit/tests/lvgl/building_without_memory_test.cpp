#if defined(LVGL_HOST_TEST)
/**
 * @file  building_without_memory_test.cpp
 * @brief SubPage::open() and ui_try_build() when memory is refused: for LVGL with any amount left, and at the first, a
 *        middle and the last piece of the build. Either everything is there, or nothing is left and the person is told.
 */
#include "app_on_page.h"
#include "app_page.h"
#include "ticking_page.h"
#include "tools/host_test.h"
#include "ui_kit/made.h"
#include "ui_kit/sub_page.h"

#include <functional>

typedef std::function<void(lv_obj_t *parent)> Rows;
static constexpr int PIECES = 12;

/* As many labels, and std::bad_alloc in place of the one with this number, as ui_made() and new throw it. */
static Rows rows_without(int refused)
{
    return [refused](lv_obj_t *parent) {
        for (int i = 0; i < PIECES; i++) {
            if (i == refused) throw std::bad_alloc();
            lv_label_set_text(ui_made(lv_label_create(ui_made(lv_obj_create(parent)))), "row");
        }
    };
}
static const Rows ALL_ROWS = rows_without(-1);

static bool is_person_told() { return find_text(lv_layer_top(), "Not enough memory") != nullptr; }

/* Until the toast of the test before is gone. */
static void forget_toast() { ScriptedScreen::get().run(2000); }

TEST(sub_page_that_cannot_be_built_is_gone_at_once)
{
    AppPage app;
    int built = 0, left = 0;
    SubPage page([&] { left++; });
    for (int refused : { 0, PIECES / 2, PIECES - 1 }) {
        forget_toast();
        const size_t before = lvgl_blocks();
        EXPECT_FALSE(page.open(app.button, "Title", rows_without(refused)));
        EXPECT_EQ(left, ++built);               /* once for each, or a timer it had started would go on */
        EXPECT_TRUE(is_person_told());
        EXPECT_TRUE(page.content() == nullptr);
        EXPECT_EQ(app.pages_over(), 0u);
        forget_toast();
        EXPECT_TRUE(lvgl_blocks() <= before);
    }
    EXPECT_TRUE(page.open(app.button, "Title", ALL_ROWS));
    EXPECT_EQ(left, built);
    EXPECT_FALSE(is_person_told());
    EXPECT_EQ(lv_obj_get_child_count(page.content()), unsigned(PIECES));
}

/* All that LVGL takes to open it and to show it. */
template <typename Work> static size_t memory_for(Work work)
{
    LvglShortage plenty;
    plenty.allow(SIZE_MAX / 2);
    work();
    return plenty.most_held();
}

/* The point of asking first: on the watch the first refusal restarts the firmware. */
TEST(sub_page_never_lets_lvgl_run_out_whatever_is_left)
{
    AppPage app;
    SubPage page;
    const size_t needed = memory_for([&] {
        page.open(app.button, "Title", ALL_ROWS);
        app.screen.run(SLIDE_MS);
    });
    page.close();
    forget_toast();
    EXPECT_TRUE(needed <= SubPage::ROOM);
    bool was_opened = false;
    for (size_t left = 0; left <= SubPage::ROOM; left += SubPage::ROOM / 64) {
        LvglShortage shortage;
        shortage.allow(left);
        const bool is_open = page.open(app.button, "Title", ALL_ROWS);
        app.screen.run(SLIDE_MS);
        EXPECT_EQ(is_open, page.content() != nullptr);
        EXPECT_EQ(app.pages_over(), is_open ? 1u : 0u);
        EXPECT_EQ(shortage.refused(), 0);
        was_opened |= is_open;
        page.close();
        app.screen.run(SLIDE_MS);
    }
    EXPECT_TRUE(was_opened);
}

TEST(sub_page_asks_for_the_room_its_app_names)
{
    AppPage app;
    SubPage page;
    LvglShortage shortage;
    shortage.allow(SubPage::ROOM + 1024);
    EXPECT_FALSE(page.open(app.button, "Title", ALL_ROWS, 2 * SubPage::ROOM));
    EXPECT_TRUE(page.open(app.button, "Title", ALL_ROWS));
}

TEST(sub_page_that_is_open_stays_when_there_is_no_room_for_the_next)
{
    AppPage app;
    int left = 0;
    SubPage page([&] { left++; });
    page.open(app.button, "First", ALL_ROWS);
    lv_obj_t *first = page.content();
    app.screen.run(SLIDE_MS);
    {
        LvglShortage nothing_left;
        EXPECT_FALSE(page.open(app.button, "Second", ALL_ROWS));
    }
    EXPECT_TRUE(page.content() == first);
    EXPECT_EQ(left, 0);
}

TEST(sub_page_closed_while_it_is_built_and_then_without_memory)
{
    AppPage app;
    SubPage page;
    EXPECT_FALSE(page.open(app.button, "Title", [&](lv_obj_t *) {
        page.close();
        throw std::bad_alloc();
    }));
    EXPECT_EQ(app.pages_over(), 0u);
    app.screen.run(SLIDE_MS);
    EXPECT_TRUE(page.open(app.button, "Title", ALL_ROWS));
}

/* It writes to a label that is gone unless `left` stops it. */
TEST(sub_page_whose_build_started_a_timer_and_then_failed_leaves_none)
{
    AppPage app;
    std::string heard;
    TickingPage ticking("t", heard);
    EXPECT_FALSE(ticking.page.open(app.button, "Title", [&](lv_obj_t *content) {
        ticking.build(content);
        throw std::bad_alloc();
    }));
    EXPECT_EQ(heard, "t");
    app.screen.run(SLIDE_MS);
}

/* It does not ask for room first, so it has to be little. */
TEST(sub_page_that_goes_takes_little_memory)
{
    AppPage app;
    SubPage page;
    page.open(app.button, "Title", ALL_ROWS);
    app.screen.run(SLIDE_MS);
    EXPECT_TRUE(memory_for([&] {
        page.close();
        app.screen.run(SLIDE_MS);
    }) < 4096);
}

TEST(part_of_a_page_that_cannot_be_built_leaves_what_was_there)
{
    AppPage app;
    const uint32_t before = lv_obj_get_child_count(app.content);
    for (int refused : { 0, PIECES / 2, PIECES - 1 }) {
        forget_toast();
        EXPECT_FALSE(ui_try_build(app.content, rows_without(refused)));
        EXPECT_TRUE(is_person_told());
        EXPECT_EQ(lv_obj_get_child_count(app.content), before);
        EXPECT_TRUE(lv_obj_get_child(app.content, 0) == app.button);
    }
    EXPECT_TRUE(ui_try_build(app.content, ALL_ROWS));
    EXPECT_EQ(lv_obj_get_child_count(app.content), before + PIECES);
}

TEST(part_of_a_page_never_lets_lvgl_run_out_whatever_is_left)
{
    AppPage app;
    lv_obj_t *part = lv_obj_create(app.content);
    app.screen.run(50);
    EXPECT_TRUE(memory_for([&] {
        ui_try_build(part, ALL_ROWS);
        app.screen.run(50);
    }) <= UI_ROOM_FOR_PART);
    for (size_t left = 0; left <= UI_ROOM_FOR_PART; left += UI_ROOM_FOR_PART / 32) {
        lv_obj_clean(part);
        forget_toast();                 /* and nothing is left to be drawn, which takes memory too */
        LvglShortage shortage;
        shortage.allow(left);
        const bool is_built = ui_try_build(part, ALL_ROWS);
        app.screen.run(50);
        EXPECT_EQ(lv_obj_get_child_count(part), is_built ? unsigned(PIECES) : 0u);
        EXPECT_EQ(shortage.refused(), 0);
    }
}
#endif /* LVGL_HOST_TEST */
