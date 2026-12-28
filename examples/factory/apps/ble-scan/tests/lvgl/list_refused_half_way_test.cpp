#if defined(LVGL_HOST_TEST)
/**
 * @file  list_refused_half_way_test.cpp
 * @brief Both lists of devices when the room was granted and LVGL is refused a widget all the same, in the middle of the
 *        new rows: the old rows stay, and each still opens the device it shows.
 */
#include "open_board_screen.h"
#include "open_watch_screen.h"

#include "tools/host_test.h"

using namespace ble_scan;

namespace {

constexpr size_t PLENTY = 1024 * 1024;

/* LVGL 9.5 of the simulator ends the program instead of returning nullptr. */
bool ends_lvgl_the_program()
{
    if (lv_version_minor() >= 6) return false;
    printf("       skipped with LVGL 9.%d: a widget that is refused\n", lv_version_minor());
    return true;
}

/* Two rows, and then a drawing with others in front of them. */
template <typename Screen> void hear_two(Screen &screen)
{
    screen.bluetooth.hear(1, "Fan", -40);
    screen.bluetooth.hear(2, "Lock", -60);
    screen.finish_scan();
    screen.click(screen.scan_button());
}

template <typename Screen> void hear_others_in_front(Screen &screen)
{
    screen.bluetooth.hear(1, "Fan", -90);
    screen.hear_lamps(30);
}

/* From the `from_child`th child of `box` on, one widget like `like` is refused, after `before` others. */
class RefusedInRows {
public:
    RefusedInRows(lv_obj_t *box, uint32_t from_child, lv_obj_t *like, int before)
        : box_(box), from_child_(from_child), like_(like), before_(before)
    {
        shortage_.allow(PLENTY);
        lv_obj_add_event_cb(box, [](lv_event_t *event) {
            RefusedInRows &self = *static_cast<RefusedInRows *>(lv_event_get_user_data(event));
            if (lv_event_get_target_obj(event) != self.box_) return;           /* a widget in a row */
            if (lv_obj_get_child_count(self.box_) != self.from_child_) return;
            self.shortage_.refuse_one_like(self.like_, self.before_);
        }, LV_EVENT_CHILD_CREATED, this);
    }
    RefusedInRows(const RefusedInRows &) = delete;
    RefusedInRows &operator=(const RefusedInRows &) = delete;
    ~RefusedInRows() { lv_obj_remove_event_cb_with_user_data(box_, nullptr, this); }

    int refused() const { return shortage_.refused(); }

private:
    lv_obj_t *box_;
    uint32_t from_child_;
    lv_obj_t *like_;
    int before_;
    LvglShortage shortage_;
};

/* One drawing while a scan runs: it is due after two seconds. */
void run_one_drawing(OpenScannerScreen &screen) { screen.run(2600); }

}   // namespace

/* The rows of the watch come from ui_create_card_signal_row(), which does not say when LVGL refuses a part of it.
 * What can be refused is the note below the 24 rows: by then the ids of all of them have been written. */
TEST(ble_watch_rows_open_their_own_device_after_the_note_below_new_ones_was_refused)
{
    if (ends_lvgl_the_program()) return;
    OpenWatch watch;
    hear_two(watch);
    lv_obj_t *const fan = watch.row_of("Fan"), *const lock = watch.row_of("Lock");
    {
        /* Each row has a line under it. Its name, its detail and its signal come after that. */
        RefusedInRows shortage(watch.box(), 2 * (2 + 24), watch.text("Nearby"), 3);
        hear_others_in_front(watch);
        run_one_drawing(watch);
        EXPECT_EQ(shortage.refused(), 1);
    }
    EXPECT_EQ(rows_of(watch.box()).size(), 2u);
    EXPECT_TRUE(watch.lists("Fan") && watch.row_of("Fan") == fan);
    EXPECT_TRUE(watch.lists("Lock") && watch.row_of("Lock") == lock);
    EXPECT_TRUE(find_text(lv_layer_top(), "Not enough memory") != nullptr);
    watch.click(fan);
    watch.run(50);
    EXPECT_EQ(watch.value("Address"), "c8:2b:96:11:04:01  Public");
    watch.go_back();
    watch.click(lock);
    watch.run(50);
    EXPECT_EQ(watch.value("Address"), "c8:2b:96:11:04:02  Public");
    watch.go_back();
    watch.run(3000);
    EXPECT_TRUE(watch.lists("Lamp 0"));
}

/* A drawing that does not get to its end leaves no trace. `before`: so many widgets of this kind come before the refused one. */
static void expect_board_keeps_its_rows(const lv_obj_class_t &kind, int before)
{
    OpenBoard board;
    hear_two(board);
    lv_obj_t *const lock = board.row_of("Lock");
    lv_group_focus_obj(lock);
    board.run(400);
    const uint32_t reached = lv_group_get_obj_count(board.group());
    {
        RefusedInRows shortage(board.box(), 2 + 1, find_widget(lock, &kind), before);
        hear_others_in_front(board);
        run_one_drawing(board);
        EXPECT_EQ(shortage.refused(), 1);
    }
    EXPECT_EQ(lv_obj_get_child_count(board.box()), 2u);
    EXPECT_EQ(lv_group_get_obj_count(board.group()), reached);
    EXPECT_TRUE(lv_group_get_focused(board.group()) == lock);
    EXPECT_FALSE(board.is_seen("Only 24 of 32 named devices listed."));
    if (!board.lists("Lock") || board.row_of("Lock") != lock) return;
    board.click(lock);
    EXPECT_EQ(board.selected("Name"), "Lock");
    EXPECT_TRUE(board.is_marked("Lock"));
    EXPECT_FALSE(board.is_marked("Fan"));
    board.run(3000);
    EXPECT_TRUE(board.lists("Lamp 0"));
}

TEST(ble_board_rows_stay_and_select_their_own_device_when_a_text_of_new_ones_was_refused)
{
    if (ends_lvgl_the_program()) return;
    for (int before = 0; before < 24 * 4; before += 5) expect_board_keeps_its_rows(lv_label_class, before);
}

TEST(ble_board_rows_stay_and_select_their_own_device_when_a_bar_of_new_ones_was_refused)
{
    if (ends_lvgl_the_program()) return;
    for (int before : { 0, 12, 23 }) expect_board_keeps_its_rows(lv_bar_class, before);
}
#endif /* LVGL_HOST_TEST */
