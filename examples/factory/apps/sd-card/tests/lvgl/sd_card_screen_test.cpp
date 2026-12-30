#if defined(LVGL_HOST_TEST)
/**
 * @file  sd_card_screen_test.cpp
 * @brief What the page says of a card, and that it is on the display before what holds the thread begins.
 */
#include "open_sd_card.h"
#include "tools/host_test.h"

using namespace sd_card;

namespace {

/* What the first label of a kind of text on the page was when it was last drawn. */
struct DrawnText {
    explicit DrawnText(lv_obj_t *label)
    {
        lv_obj_add_event_cb(label, [](lv_event_t *event) {
            static_cast<DrawnText *>(lv_event_get_user_data(event))->text = lv_label_get_text(lv_event_get_target_obj(event));
        }, LV_EVENT_DRAW_MAIN_END, this);
    }
    std::string text;
};

/* Where the card and each of its rows is: top and bottom. */
typedef std::vector<int32_t> Places;
Places places_in(lv_obj_t *card)
{
    lv_obj_update_layout(card);
    lv_area_t area;
    lv_obj_get_coords(card, &area);
    Places places = { area.y1, area.y2 };
    for (uint32_t i = 0; i < lv_obj_get_child_count(card); i++) {
        lv_obj_get_coords(lv_obj_get_child(card, static_cast<int32_t>(i)), &area);
        places.push_back(area.y1);
        places.push_back(area.y2);
    }
    return places;
}

int32_t farthest_move(const Places &from, const Places &to)
{
    int32_t farthest = from.size() == to.size() ? 0 : INT32_MAX;
    for (size_t i = 0; i < std::min(from.size(), to.size()); i++) farthest = std::max(farthest, std::abs(to[i] - from[i]));
    return farthest;
}

lv_obj_t *value_label(OpenPage &app, const char *title, const char *value) { return find_text(app.row(title), value); }

}   // namespace

TEST(sd_card_page_offers_to_mount_a_card_that_is_in)
{
    OpenSdCard open;
    EXPECT_EQ(words_on(open.app.status_card()).size(), 5u);         /* title, icon, "Card", its value and the button */
    EXPECT_EQ(open.app.value("Card"), "Not mounted");
    EXPECT_TRUE(open.app.shows("Mount card"));
    EXPECT_TRUE(words_on(open.app.test_card()).empty());
    EXPECT_EQ(open.app.percent_in(open.app.status_card()), -1);
}

TEST(sd_card_page_follows_the_slot)
{
    OpenSdCard open;
    open.card.is_in = false;
    open.app.run(LOOK_MS);
    EXPECT_EQ(open.app.value("Card"), "No card");
    EXPECT_FALSE(open.app.shows("Mount card"));
    open.card.is_in = true;
    open.app.run(LOOK_MS);
    EXPECT_EQ(open.app.value("Card"), "Not mounted");
    EXPECT_TRUE(open.app.shows("Mount card"));
    open.card.mounted_hz = 4000000;                                 /* by the web server */
    open.app.run(LOOK_MS + 100);
    EXPECT_EQ(open.app.value("Card"), "Mounted");
    EXPECT_EQ(open.app.value("Bus speed"), "4 MHz");
    EXPECT_FALSE(open.app.shows("Mount card"));
    open.card.mounted_hz = 0;
    open.app.run(LOOK_MS);
    EXPECT_EQ(open.app.value("Card"), "Not mounted");
    EXPECT_EQ(open.app.value("Bus speed"), "");
    EXPECT_TRUE(words_on(open.app.test_card()).empty());
}

/* The page looks twice a second, but it does not wait for that when the loop of the watch was the first to know. */
TEST(sd_card_page_says_at_once_that_the_card_is_gone_when_the_loop_found_out)
{
    OpenMounted open;
    open.app.run(100);
    open.card.doubts = 1000;
    open.app.run(LOOK_MS);
    for (int times = 0; times < 5; times++) {
        EXPECT_EQ(open.app.value("Card"), "Mounted");
        open.card.poll();
        open.app.run(100);
        EXPECT_EQ(open.app.value("Card"), "No card");
        open.card.is_in = true;
        open.card.mounted_hz = 4000000;
        open.app.run(LOOK_MS + 90);                         /* the next time at another moment between two looks */
        open.card.doubts = 1000;
        open.app.run(LOOK_MS);
    }
}

TEST(sd_card_page_offers_to_mount_where_the_slot_cannot_be_seen)
{
    FakeCard card;
    card.is_in = false;
    card.when_empty = SlotState::Unknown;
    OpenSdCard open(card);
    EXPECT_EQ(open.app.value("Card"), "Not mounted");
    EXPECT_TRUE(open.app.shows("Mount card"));
}

TEST(sd_card_page_shows_what_is_known_of_a_mounted_card_and_no_more)
{
    OpenMounted open;
    open.app.run(100);
    EXPECT_EQ(open.app.value("Card"), "Mounted");
    EXPECT_EQ(open.app.value("Size"), "29.7 GB");
    EXPECT_EQ(open.app.value("Free"), "12.4 GB");
    EXPECT_EQ(open.app.value("Format"), "SD Card");
    EXPECT_EQ(open.app.value("Bus speed"), "4 MHz");
    EXPECT_EQ(open.app.value("Status"), "Not run");
    EXPECT_TRUE(open.app.shows("Test speed"));

    FakeCard card = a_mounted_card();
    card.tells_speed = card.knows_space = false;
    card.bytes = 0;
    OpenSdCard silent(card);
    silent.app.run(100);
    EXPECT_EQ(silent.app.value("Card"), "Mounted");
    for (const char *title : { "Size", "Free", "Bus speed" }) EXPECT_EQ(silent.app.value(title), "");
    EXPECT_EQ(silent.card.counts, 0);
}

TEST(sd_card_page_is_drawn_before_each_speed_is_tried)
{
    OpenDead open;
    DrawnText drawn(value_label(open.app, "Card", "Not mounted"));
    std::vector<std::string> on_display;
    open.card.before_a_try = [&](uint32_t) { on_display.push_back(drawn.text); };
    open.app.tap("Mount card");
    open.app.run(ENOUGH_MS);
    EXPECT_EQ(on_display.size(), open.card.tries.size());
    EXPECT_EQ(on_display.front(), "Mounting 4 MHz");
    for (size_t i = 0; i < on_display.size(); i++) {
        EXPECT_EQ(on_display[i], std::string("Mounting ") + speed_text(open.card.tries[i]).data());
    }
    EXPECT_EQ(open.app.value("Card"), "Mount failed");
    EXPECT_EQ(open.app.percent_in(open.app.status_card()), -1);
    EXPECT_TRUE(open.app.shows("Mount card"));
}

static void lvgl_has_just_drawn()
{
    lv_timer_reset(lv_display_get_refr_timer(lv_display_get_default()));
}

/* LVGL has drawn just before the page shows the next speed, so it does not do so again in that round. And the thread has
 * something else to do again and again, so everything is due each time, the timer of the page before the one that draws. */
TEST(sd_card_page_is_drawn_before_each_speed_is_tried_on_a_busy_watch)
{
    for (const uint32_t busy_ms : { 20, 50, 100 }) {
        for (const uint32_t held_ms : { 0, 5, 10, 15 }) {
            OpenDead open;
            DrawnText drawn(value_label(open.app, "Card", "Not mounted"));
            std::vector<std::string> on_display;
            open.card.before_a_try = [&](uint32_t) { on_display.push_back(drawn.text); };
            open.app.press("Mount card");
            open.app.run(held_ms);
            open.app.screen.finger.down = false;
            for (int round = 0; round < 10 && open.app.shows("Mount card"); round++) {
                lvgl_has_just_drawn();
                open.app.run(5);
            }
            EXPECT_TRUE(on_display.empty());
            for (size_t round = 0, tried = 0; round < 200 && open.card.mounts_under_way > 0; round++) {
                open.app.screen.stall(busy_ms);
                if (open.card.tries.size() > tried) lvgl_has_just_drawn();
                tried = open.card.tries.size();
                open.app.run(5);
            }
            EXPECT_EQ(on_display.size(), 4u);
            for (size_t i = 0; i < on_display.size(); i++) {
                EXPECT_EQ(on_display[i], std::string("Mounting ") + speed_text(open.card.tries[i]).data());
            }
        }
    }
}

TEST(sd_card_page_is_drawn_before_a_speed_test_begins)
{
    OpenMounted open;
    open.app.run(100);
    DrawnText drawn(value_label(open.app, "Status", "Not run"));
    std::string on_display;
    open.card.file.before_it_is_made = [&] { on_display = drawn.text; };
    open.app.tap("Test speed");
    open.app.run(ENOUGH_MS);
    EXPECT_EQ(on_display, "Testing...");
}

TEST(sd_card_page_mounts_a_card_and_begins_at_its_top_then)
{
    OpenSdCard open;
    open.app.tap("Mount card");
    open.app.run(200);
    EXPECT_EQ(open.app.value("Card"), "Mounted");
    EXPECT_EQ(open.app.value("Bus speed"), "4 MHz");
    EXPECT_EQ(lv_obj_get_scroll_y(open.app.page()), 0);
    lv_obj_scroll_to_view_recursive(open.app.button("Test speed"), LV_ANIM_OFF);
    EXPECT_TRUE(lv_obj_get_scroll_y(open.app.page()) > 0);
    open.app.run(3 * LOOK_MS);
    EXPECT_TRUE(lv_obj_get_scroll_y(open.app.page()) > 0);          /* the look leaves it where the person has it */
    open.card.is_in = false;
    open.app.run(LOOK_MS);
    EXPECT_EQ(lv_obj_get_scroll_y(open.app.page()), 0);
}

TEST(sd_card_page_has_nothing_to_tap_while_it_mounts_and_moves_by_one_line_at_most)
{
    for (const Board board : { Board::Ultra, Board::Pager }) {
        /* On the watch the text of a mount takes a second line. On the pager only the frame of the row with the focus comes and
         * goes, as when the wheel turns. */
        const int32_t second_line = lv_font_get_line_height(&lv_font_montserrat_32) + 4;
        const int32_t farthest = board == Board::Pager ? 2 : second_line;
        const OnBoard with(board);
        OpenDead open;
        lv_group_focus_obj(open.app.button("Mount card"));
        open.app.run(300);
        const Places before = places_in(open.app.status_card());
        open.app.tap("Mount card");
        for (int round = 0; round < 1000 && open.app.value("Card") != "Mount failed"; round++) {
            EXPECT_FALSE(open.app.shows("Mount card"));
            EXPECT_TRUE(open.app.percent_in(open.app.status_card()) >= 0);
            EXPECT_TRUE(farthest_move(before, places_in(open.app.status_card())) <= farthest);
            open.app.run(5);
        }
        EXPECT_TRUE(open.app.shows("Mount card"));
        open.app.run(300);
        EXPECT_EQ(farthest_move(before, places_in(open.app.status_card())), 0);
        EXPECT_EQ(open.card.mounts_under_way, 0);
    }
}

TEST(sd_card_page_waits_with_a_mount_while_a_finger_is_down)
{
    OpenDead open;
    open.app.tap("Mount card");
    for (int round = 0; round < 100 && open.card.tries.empty(); round++) open.app.run(10);
    EXPECT_EQ(open.card.tries.size(), 1u);
    open.app.screen.press(open.app.screen.finger, 100, 400);
    const size_t tries = open.card.tries.size();
    open.app.run(LOOK_MS);
    EXPECT_EQ(open.card.tries.size(), tries);
    open.app.screen.lift(open.app.screen.finger);
    open.app.run(ENOUGH_MS);
    EXPECT_EQ(open.app.value("Card"), "Mount failed");
}

TEST(sd_card_page_is_not_drawn_again_while_nothing_changes)
{
    for (const FakeCard &card : { FakeCard(), a_mounted_card() }) {
        OpenSdCard open(card);
        open.app.run(500);
        int drawn = 0;
        lv_obj_add_event_cb(open.app.page(), [](lv_event_t *event) {
            ++*static_cast<int *>(lv_event_get_user_data(event));
        }, LV_EVENT_DRAW_MAIN, &drawn);
        const int looks = open.card.looks;
        open.app.run(5 * LOOK_MS);
        EXPECT_TRUE(open.card.looks >= looks + 5);
        EXPECT_EQ(drawn, 0);
    }
}
#endif /* LVGL_HOST_TEST */
