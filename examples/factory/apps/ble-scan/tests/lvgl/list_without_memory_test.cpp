#if defined(LVGL_HOST_TEST)
/**
 * @file  list_without_memory_test.cpp
 * @brief Both lists of devices when LVGL has no memory for new rows: they keep the rows they have, whole and with their
 *        own devices, the person is told once, and the next drawing tries again.
 */
#include "open_board_screen.h"
#include "open_watch_screen.h"
#include "ui_kit/try_build.h"

#include "tools/host_test.h"

using namespace ble_scan;

namespace {

constexpr size_t ENOUGH_FOR_A_MESSAGE = 12 * 1024;
constexpr size_t ENOUGH_FOR_ALL = 256 * 1024;

/* How often "Not enough memory" comes up within this time, after a moment in which it was gone. */
int times_told(OpenScannerScreen &screen, uint32_t ms)
{
    int count = 0;
    bool is_there = false;
    for (uint32_t passed = 0; passed < ms; passed += 50) {
        screen.run(50);
        const bool was_there = is_there;
        is_there = find_text(lv_layer_top(), "Not enough memory") != nullptr;
        if (is_there && !was_there) count++;
    }
    return count;
}

/* One row, and then memory for no more while 24 others are heard. */
template <typename Screen> void hear_one(Screen &screen)
{
    screen.bluetooth.hear(1, "Fan", -50);
    screen.finish_scan();
    screen.run(2000);
    screen.click(screen.control("Scan"));
}

template <typename Screen> void keeps_its_rows()
{
    Screen screen;
    hear_one(screen);
    lv_obj_t *const row = screen.row_of("Fan");
    {
        LvglShortage shortage;
        shortage.allow(ENOUGH_FOR_A_MESSAGE);
        screen.hear_lamps(30);
        screen.run(10000);
        EXPECT_EQ(shortage.refused(), 0);
        EXPECT_EQ(lv_obj_get_child_count(screen.box()), 1u);
        EXPECT_TRUE(screen.lists("Fan") && screen.row_of("Fan") == row);
    }
    screen.run(3600);
    EXPECT_TRUE(screen.lists("Lamp 0"));
    EXPECT_TRUE(screen.lists("Fan") && screen.row_of("Fan") != row);
}

template <typename Screen> void tells_it_once()
{
    Screen screen;
    hear_one(screen);
    for (int shortages = 0; shortages < 2; shortages++) {
        {
            LvglShortage shortage;
            shortage.allow(ENOUGH_FOR_A_MESSAGE);
            screen.hear_lamps(30);
            EXPECT_EQ(times_told(screen, 12000), 1);
        }
        EXPECT_EQ(times_told(screen, 4000), 0);
        EXPECT_TRUE(screen.lists("Lamp 0"));
        screen.click(screen.control("Scan"));
    }
}

/* On the watch the first refusal restarts the firmware. */
template <typename Screen> void never_lets_lvgl_run_out()
{
    bool was_drawn = false, was_refused = false;
    for (size_t left = ENOUGH_FOR_A_MESSAGE; left <= ENOUGH_FOR_ALL; left += 8 * 1024) {
        Screen screen;
        hear_one(screen);
        LvglShortage shortage;
        shortage.allow(left);
        screen.hear_lamps(30);
        screen.run(3000);
        const bool is_drawn = screen.lists("Lamp 0");
        EXPECT_EQ(shortage.refused(), 0);
        EXPECT_EQ(is_drawn, screen.lists("Lamp 22"));           /* Fan and 23 lamps, or none */
        was_drawn |= is_drawn;
        was_refused |= !is_drawn;
    }
    EXPECT_TRUE(was_drawn);
    EXPECT_TRUE(was_refused);
}

/* What ui_try_build() asks for by itself is enough for a few rows, but not for 24. */
template <typename Screen> void asks_for_the_room_of_its_rows()
{
    Screen screen;
    hear_one(screen);
    LvglShortage shortage;
    shortage.allow(UI_ROOM_FOR_PART + 8 * 1024);
    screen.hear_lamps(2);
    screen.run(3000);
    EXPECT_EQ(lv_obj_get_child_count(screen.box()), 3u);
    screen.hear_lamps(30);
    screen.run(3000);
    EXPECT_EQ(lv_obj_get_child_count(screen.box()), 3u);
    EXPECT_EQ(shortage.refused(), 0);
}

}   // namespace

TEST(ble_watch_list_without_memory_keeps_its_rows) { keeps_its_rows<OpenWatch>(); }
TEST(ble_board_list_without_memory_keeps_its_rows) { keeps_its_rows<OpenBoard>(); }
TEST(ble_watch_list_without_memory_tells_it_once) { tells_it_once<OpenWatch>(); }
TEST(ble_board_list_without_memory_tells_it_once) { tells_it_once<OpenBoard>(); }
TEST(ble_watch_list_asks_for_the_room_of_its_rows) { asks_for_the_room_of_its_rows<OpenWatch>(); }
TEST(ble_board_list_asks_for_the_room_of_its_rows) { asks_for_the_room_of_its_rows<OpenBoard>(); }
TEST(ble_watch_list_never_lets_lvgl_run_out) { never_lets_lvgl_run_out<OpenWatch>(); }
TEST(ble_board_list_never_lets_lvgl_run_out) { never_lets_lvgl_run_out<OpenBoard>(); }

/* The rows that stay are still those of their own devices, although the order has changed. */
TEST(ble_watch_row_that_stayed_without_memory_opens_its_own_device)
{
    OpenWatch watch;
    watch.bluetooth.hear(1, "Fan", -40);
    watch.bluetooth.hear(2, "Lock", -60);
    watch.finish_scan();
    watch.click(watch.control("Scan"));
    {
        LvglShortage shortage;
        shortage.allow(ENOUGH_FOR_A_MESSAGE);
        watch.bluetooth.hear(1, "Fan", -90);
        watch.hear_lamps(30);
        watch.run(6000);
        EXPECT_EQ(shortage.refused(), 0);
    }
    EXPECT_TRUE(watch.lists("Lock"));
    watch.open_device("Lock");
    EXPECT_EQ(watch.value("Address"), "c8:2b:96:11:04:02  Public");
}

TEST(ble_board_row_that_stayed_without_memory_keeps_the_focus_and_selects_its_own_device)
{
    OpenBoard board;
    board.bluetooth.hear(1, "Fan", -40);
    board.bluetooth.hear(2, "Lock", -60);
    board.finish_scan();
    lv_obj_t *const row = board.row_of("Lock");
    lv_group_focus_obj(row);
    board.run(500);
    board.click(board.control("Scan"));
    {
        LvglShortage shortage;
        shortage.allow(ENOUGH_FOR_A_MESSAGE);
        board.bluetooth.hear(1, "Fan", -90);
        board.hear_lamps(30);
        board.run(6000);
        EXPECT_EQ(shortage.refused(), 0);
        EXPECT_FALSE(board.is_seen("Only 24 of 32 named devices listed."));
    }
    EXPECT_TRUE(lv_group_get_focused(board.group()) == row);
    board.click(row);
    EXPECT_EQ(board.selected("Name"), "Lock");
    EXPECT_TRUE(board.is_marked("Lock"));
    board.run(3600);
    EXPECT_TRUE(board.lists("Lock") && board.row_of("Lock") != row);
    EXPECT_TRUE(board.lists("Lock") && lv_group_get_focused(board.group()) == board.row_of("Lock"));
    EXPECT_TRUE(board.is_seen("Only 24 of 32 named devices listed."));
}

/* The list was cleared: only the note is left to draw, and it takes more than there is. */
TEST(ble_board_list_asks_for_the_room_of_its_note_too)
{
    OpenBoard board;
    hear_one(board);
    board.click(board.control("Clear"));
    board.run(1000);
    {
        LvglShortage shortage;
        shortage.allow(3 * 1024);
        board.run(3000);
        EXPECT_EQ(shortage.refused(), 0);
        EXPECT_TRUE(board.lists("Fan"));
    }
    board.run(3600);
    EXPECT_FALSE(board.lists("Fan"));
}

TEST(ble_lists_without_memory_close_properly)
{
    EXPECT_TRUE(closes_and_stops<OpenWatch>([](OpenWatch &watch) {
        hear_one(watch);
        LvglShortage shortage;
        shortage.allow(ENOUGH_FOR_A_MESSAGE);
        watch.hear_lamps(30);
        watch.run(3000);
    }));
    EXPECT_TRUE(closes_and_stops<OpenBoard>([](OpenBoard &board) {
        hear_one(board);
        LvglShortage shortage;
        shortage.allow(ENOUGH_FOR_A_MESSAGE);
        board.hear_lamps(30);
        board.run(3000);
    }));
}
#endif /* LVGL_HOST_TEST */
