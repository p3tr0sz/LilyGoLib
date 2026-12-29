#if defined(LVGL_HOST_TEST)
/**
 * @file  progress_row_test.cpp
 * @brief A row for something that takes its time: its bar comes and goes and nothing else moves, on every board.
 */
#include "card_on_page.h"
#include "tools/host_test.h"
#include "ui_kit/labels.h"
#include "ui_kit/progress_row.h"

namespace {

struct RowOnCard : CardOnPage {
    explicit RowOnCard(Board board = Board::Ultra, const char *text = "Not mounted") : CardOnPage(board)
    {
        row = progress.build(card, LV_SYMBOL_SD_CARD, "Card", text);
        below = ui_create_card_info(card, nullptr, "Size", "1 GB");
        bar = find_widget(row, &lv_bar_class);
        text_label = find_text(row, text);
    }

    bool has_bar()
    {
        screen.run(50);
        return lv_obj_is_visible(bar);
    }

    ProgressRow progress;
    lv_obj_t *row, *below, *bar, *text_label;
};

bool is_inside(const lv_area_t &inner, const lv_area_t &outer)
{
    return inner.x1 >= outer.x1 && inner.x2 <= outer.x2 && inner.y1 >= outer.y1 && inner.y2 <= outer.y2;
}

bool is_same(const lv_area_t &a, const lv_area_t &b) { return is_inside(a, b) && is_inside(b, a); }

}   // namespace

TEST(progress_row_shows_its_text_and_a_bar_only_while_something_goes_on)
{
    RowOnCard on;
    EXPECT_FALSE(on.has_bar());
    on.progress.show("Mounting 4 MHz", 0);
    EXPECT_TRUE(on.has_bar());
    EXPECT_EQ(lv_bar_get_value(on.bar), 0);
    EXPECT_EQ(whole_text(on.text_label), "Mounting 4 MHz");
    on.progress.show("Mounting 1 MHz", 83);
    EXPECT_EQ(lv_bar_get_value(on.bar), 83);
    EXPECT_EQ(whole_text(on.text_label), "Mounting 1 MHz");
    on.progress.show("Mounted");
    EXPECT_FALSE(on.has_bar());
    EXPECT_EQ(whole_text(on.text_label), "Mounted");
}

TEST(progress_row_stays_within_its_bar)
{
    RowOnCard on;
    on.progress.show("Busy", 250);
    EXPECT_EQ(lv_bar_get_value(on.bar), 100);
    on.progress.show("Busy", -3);
    EXPECT_EQ(lv_bar_get_value(on.bar), 0);
}

TEST(progress_row_moves_nothing_when_the_bar_comes_and_goes)
{
    for (const Board board : ALL_BOARDS) {
        RowOnCard on(board);
        const lv_area_t row = on.place_of(on.row), text = on.place_of(on.text_label), below = on.place_of(on.below);
        on.progress.show("Not mounted", 50);
        for (const bool is_shown : { true, false }) {
            EXPECT_TRUE(is_same(row, on.place_of(on.row)));
            EXPECT_TRUE(is_same(text, on.place_of(on.text_label)));
            EXPECT_TRUE(is_same(below, on.place_of(on.below)));
            if (is_shown) on.progress.show("Not mounted");
        }
    }
}

TEST(progress_row_has_its_bar_below_the_text_and_inside_the_row)
{
    for (const Board board : ALL_BOARDS) {
        for (const char *text : { "Busy", "A text that is much too long for the place beside the title" }) {
            RowOnCard on(board, text);
            on.progress.show(text, 50);
            const lv_area_t bar = on.place_of(on.bar), label = on.place_of(on.text_label);
            EXPECT_TRUE(is_inside(bar, on.place_of(on.row)));
            EXPECT_TRUE(bar.y1 > label.y2);
            EXPECT_TRUE(lv_area_get_height(&bar) >= 4);
            EXPECT_EQ(lv_area_get_width(&bar), lv_obj_get_content_width(on.row));
        }
    }
}

TEST(progress_row_is_drawn_only_when_something_changes)
{
    RowOnCard on;
    on.progress.show("Mounting 4 MHz", 17);
    on.screen.run(200);
    static int s_drawn;
    s_drawn = 0;
    const auto count_cb = [](lv_event_t *) { s_drawn++; };
    lv_obj_add_event_cb(on.row, count_cb, LV_EVENT_DRAW_MAIN, nullptr);
    on.progress.show("Mounting 4 MHz", 17);
    on.screen.run(200);
    EXPECT_EQ(s_drawn, 0);
    on.progress.show("Mounting 4 MHz", 33);
    on.screen.run(200);
    EXPECT_TRUE(s_drawn > 0);

    on.progress.show("Mounted");
    on.screen.run(200);
    s_drawn = 0;
    on.progress.show("Mounted");
    on.screen.run(200);
    EXPECT_EQ(s_drawn, 0);
}
#endif /* LVGL_HOST_TEST */
