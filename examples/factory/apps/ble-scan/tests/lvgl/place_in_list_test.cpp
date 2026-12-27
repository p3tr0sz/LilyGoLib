#if defined(LVGL_HOST_TEST)
/**
 * @file  place_in_list_test.cpp
 * @brief The list of the boards with an encoder is drawn again: the row that has the focus is in sight at once and stays
 *        there, wherever its device has gone in the order.
 */
#include "open_board_screen.h"

#include "tools/host_test.h"

using namespace ble_scan;

namespace {

/* But for the border of the box, which the tests' look has. */
bool is_whole_in(lv_obj_t *row, lv_obj_t *box)
{
    constexpr int32_t BORDER = 2;
    lv_area_t inside, outside;
    lv_obj_get_coords(row, &inside);
    lv_obj_get_coords(box, &outside);
    return inside.y1 >= outside.y1 - BORDER && inside.y2 <= outside.y2 + BORDER;
}

/* The scan button draws the list again after two seconds; in steps, so that no drawing is missed. */
void expect_in_sight_while_it_is_drawn_again(OpenBoard &board, const char *name)
{
    lv_obj_t *const before = board.row_of(name);
    for (int i = 0; i < 600 && board.row_of(name) == before; i++) board.run(5);
    EXPECT_TRUE(board.row_of(name) != before);
    const int32_t place = lv_obj_get_scroll_y(board.box());
    EXPECT_TRUE(is_whole_in(board.row_of(name), board.box()));
    EXPECT_TRUE(lv_group_get_focused(board.group()) == board.row_of(name));
    board.run(1000);
    EXPECT_EQ(lv_obj_get_scroll_y(board.box()), place);
}

void hear_twenty(OpenBoard &board, int strongest)
{
    for (int i = 0; i < 20; i++) {
        const int8_t rssi = static_cast<int8_t>(-40 - (i - strongest + 20) % 20);
        board.bluetooth.hear(static_cast<uint8_t>(100 + i), "Lamp " + std::to_string(i), rssi);
    }
}

}   // namespace

TEST(ble_board_list_keeps_the_focused_row_in_sight_when_it_is_drawn_again)
{
    for (int turned_by : { 0, 3, 7, 12, 19 }) {
        OpenBoard board;
        hear_twenty(board, 0);
        board.finish_scan();
        lv_group_focus_obj(board.row_of("Lamp 9"));
        board.run(1000);
        board.click(board.control("Scan"));
        hear_twenty(board, turned_by);
        expect_in_sight_while_it_is_drawn_again(board, "Lamp 9");
    }
}
#endif /* LVGL_HOST_TEST */
