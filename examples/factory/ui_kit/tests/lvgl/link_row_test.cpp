#if defined(LVGL_HOST_TEST)
/**
 * @file  link_row_test.cpp
 * @brief A row that shows a value and opens a page for it.
 */
#include "app_on_page.h"
#include "app_page.h"
#include "tools/host_test.h"
#include "ui_kit/cards.h"
#include "ui_kit/link_row.h"

struct TimeRow {
    AppPage app;
    int taps = 0;
    lv_obj_t *row = ui_create_link_row(ui_create_card(app.content, nullptr), LV_SYMBOL_BELL, "Time", "07:30",
                                       [](lv_event_t *event) { ++*static_cast<int *>(lv_event_get_user_data(event)); }, &taps);

    lv_obj_t *label() const { return lv_obj_get_child(row, -1); }
    std::string text() const { return lv_label_get_text(label()); }
};

TEST(link_row_shows_its_title_and_the_value_with_an_arrow)
{
    TimeRow time;
    EXPECT_TRUE(find_text(time.row, "Time") != nullptr);
    EXPECT_EQ(time.text(), "07:30  " LV_SYMBOL_RIGHT);
    ui_set_link_value(time.row, "08:00");
    EXPECT_EQ(time.text(), "08:00  " LV_SYMBOL_RIGHT);
    ui_set_link_value(time.row, "");
    EXPECT_EQ(time.text(), "  " LV_SYMBOL_RIGHT);
}

TEST(link_row_without_a_value_yet_shows_two_dashes)
{
    AppPage app;
    lv_obj_t *const row = ui_create_link_row(app.content, nullptr, "Time", nullptr, [](lv_event_t *) {}, nullptr);
    EXPECT_STREQ(lv_label_get_text(lv_obj_get_child(row, -1)), "--  " LV_SYMBOL_RIGHT);
}

TEST(link_row_opens_with_a_tap_anywhere_on_it)
{
    TimeRow time;
    time.app.screen.run(50);
    for (lv_obj_t *widget : { time.row, time.label() }) {
        lv_area_t area;
        lv_obj_get_coords(widget, &area);
        time.app.screen.press(time.app.screen.finger, (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2);
        time.app.screen.lift(time.app.screen.finger);
    }
    EXPECT_EQ(time.taps, 2);
}
#endif /* LVGL_HOST_TEST */
