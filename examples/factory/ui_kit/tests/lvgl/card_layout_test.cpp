#if defined(LVGL_HOST_TEST)
/**
 * @file  card_layout_test.cpp
 * @brief The grid of equal cells, and the lines between the rows of a card when some of them are hidden.
 */
#include "board_of_test.h"
#include "scripted_screen.h"
#include "tools/host_test.h"
#include "ui_kit/card_dividers.h"
#include "ui_kit/cards.h"

struct LinedCard {
    static constexpr int ROWS = 3;
    lv_obj_t *card, *rows[ROWS], *lines[ROWS];

    LinedCard()
    {
        ScriptedScreen::get();
        card = ui_create_card(lv_screen_active(), nullptr);
        for (int i = 0; i < ROWS; i++) {
            rows[i] = ui_create_card_item(card, nullptr, "Row", nullptr);
            lines[i] = lv_obj_get_sibling(rows[i], 1);
        }
    }
    ~LinedCard() { lv_obj_delete(card); }

    bool has_line(int row) const { return !lv_obj_has_flag(lines[row], LV_OBJ_FLAG_HIDDEN); }
};

TEST(hidden_row_takes_the_line_under_it_along_and_brings_it_back)
{
    LinedCard card;
    ui_card_row_set_hidden(card.rows[0], true);
    EXPECT_TRUE(lv_obj_has_flag(card.rows[0], LV_OBJ_FLAG_HIDDEN));
    EXPECT_TRUE(!card.has_line(0) && card.has_line(1) && !card.has_line(2));
    ui_card_row_set_hidden(card.rows[0], false);
    EXPECT_FALSE(lv_obj_has_flag(card.rows[0], LV_OBJ_FLAG_HIDDEN));
    EXPECT_TRUE(card.has_line(0) && card.has_line(1) && !card.has_line(2));
}

TEST(last_row_that_shows_has_no_line)
{
    LinedCard card;
    ui_card_row_set_hidden(card.rows[2], true);
    EXPECT_TRUE(card.has_line(0) && !card.has_line(1));
    ui_card_row_set_hidden(card.rows[1], true);
    EXPECT_FALSE(card.has_line(0));
    ui_card_row_set_hidden(card.rows[2], false);
    EXPECT_FALSE(card.has_line(1));
}

TEST(row_without_a_line_never_gets_one)
{
    LinedCard card;
    ui_card_row_without_divider(card.rows[1]);
    EXPECT_TRUE(card.has_line(0) && !card.has_line(1));
    ui_card_row_set_hidden(card.rows[1], true);
    ui_card_row_set_hidden(card.rows[1], false);
    EXPECT_FALSE(card.has_line(1));
    ui_card_row_without_divider(card.rows[2]);
    ui_create_card_item(card.card, nullptr, "One more", nullptr);
    EXPECT_FALSE(card.has_line(2));
}

TEST(line_shows_between_two_rows_and_on_a_small_screen_below_the_last_one_too)
{
    LinedCard watch;
    EXPECT_TRUE(watch.has_line(0) && watch.has_line(1) && !watch.has_line(2));
    const OnBoard s3(Board::S3);
    LinedCard board;
    EXPECT_TRUE(board.has_line(0) && board.has_line(1) && board.has_line(2));
}

/* The last thing on its parent, or before something that is no line. */
TEST(row_without_a_line_leaves_other_widgets_alone)
{
    LinedCard card;
    lv_obj_t *last = lv_obj_create(card.card);
    ui_card_row_without_divider(last);
    ui_card_row_without_divider(card.lines[2]);
    EXPECT_FALSE(lv_obj_has_flag(last, LV_OBJ_FLAG_HIDDEN));
}

TEST(cells_of_a_grid_fill_its_width_up_to_the_most_they_may_have)
{
    ScriptedScreen::get();
    lv_obj_t *parent = lv_obj_create(lv_screen_active());
    lv_obj_remove_style_all(parent);
    lv_obj_set_size(parent, 320, 300);
    lv_obj_t *grid = ui_create_grid(parent, 10);
    EXPECT_EQ(ui_grid_cell_size(grid, 3), 100);
    EXPECT_EQ(ui_grid_cell_size(grid, 3, 80), 80);
    EXPECT_EQ(ui_grid_cell_size(grid, 0), 320);
    EXPECT_EQ(ui_grid_cell_size(grid, 200), 1);
    lv_obj_t *cells[4];
    for (lv_obj_t *&cell : cells) {
        cell = lv_obj_create(grid);
        lv_obj_set_size(cell, 100, 100);
    }
    lv_obj_update_layout(grid);
    EXPECT_EQ(lv_obj_get_x(cells[2]), 220);
    EXPECT_EQ(lv_obj_get_y(cells[3]), 110);
    lv_obj_delete(parent);
}
#endif /* LVGL_HOST_TEST */
