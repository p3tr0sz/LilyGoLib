#if defined(LVGL_HOST_TEST)
/**
 * @file  angle_numbers_test.cpp
 * @brief The size of the numbers on a high and on a low card, and that the dial beside them holds still. The numbers have
 *        fonts of their own here, as high as those of the watch, but wider.
 */
#include "apps/motion-sensor/ui/angle_numbers.h"
#include "apps/motion-sensor/ui/dial.h"
#include "tools/host_test.h"
#include "ui_kit/tests/lvgl/board_of_test.h"
#include "ui_kit/tests/lvgl/scripted_screen.h"

using motion_sensor::AngleNumbers;

namespace {

/* With the glyphs of the default font, but twice as far apart: numbers wider than their names. */
lv_font_t font_as_high_as(int32_t height)
{
    lv_font_t font = *LV_FONT_DEFAULT;
    font.line_height = height;
    font.get_glyph_dsc = [](const lv_font_t *, lv_font_glyph_dsc_t *glyph, uint32_t letter, uint32_t next) {
        const lv_font_t *plain = LV_FONT_DEFAULT;
        const bool is_there = plain->get_glyph_dsc(plain, glyph, letter, next);
        glyph->adv_w *= 2;
        return is_there;
    };
    return font;
}

const lv_font_t LARGE = font_as_high_as(36), SMALL = font_as_high_as(27);

class Card {
public:
    explicit Card(int32_t height)
    {
        ScriptedScreen::get();
        card_ = lv_obj_create(lv_screen_active());
        lv_obj_set_size(card_, 300, height);
        lv_obj_set_style_pad_all(card_, 0, 0);
        lv_obj_set_style_border_width(card_, 0, 0);
        lv_obj_set_flex_flow(card_, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(card_, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        dial_.build(card_);
        numbers.build(card_, { &LARGE, &SMALL });
        lv_obj_update_layout(card_);
    }
    ~Card() { lv_obj_delete(card_); }

    int32_t height_of_column() const { return lv_obj_get_height(numbers.widget()); }
    bool has_only(const lv_font_t &font) const
    {
        for (int32_t number : { 1, 3, 5 }) {            /* each after its name */
            const lv_obj_t *label = lv_obj_get_child(numbers.widget(), number);
            if (lv_obj_get_style_text_font(label, LV_PART_MAIN) != &font) return false;
        }
        return true;
    }

    /* From the left edge of the card, while all three numbers are this one. */
    int32_t place_of_dial(float number)
    {
        MotionSnapshot now;
        now.is_valid = true;
        now.roll = now.pitch = now.heading = number;
        numbers.show(now);
        lv_obj_update_layout(card_);
        return lv_obj_get_x(dial_.widget());
    }
    /* None is cut off at the edge of the column. */
    bool has_whole_numbers() const
    {
        return lv_obj_get_width(lv_obj_get_child(numbers.widget(), 1)) <= lv_obj_get_width(numbers.widget());
    }

    AngleNumbers numbers;

private:
    motion_sensor::Dial dial_;
    lv_obj_t *card_;
};

}   // namespace

TEST(sensor_has_large_numbers_on_a_card_that_leaves_8_pixels_above_and_below)
{
    const int32_t needed = Card(1000).height_of_column() + 2 * 8;
    EXPECT_TRUE(Card(1000).has_only(LARGE));
    EXPECT_TRUE(Card(needed).has_only(LARGE));
    EXPECT_TRUE(Card(needed - 1).has_only(SMALL));
}

TEST(sensor_has_small_numbers_that_keep_clear_of_the_edges_on_the_card_of_the_pager)
{
    const OnBoard pager(Board::Pager);
    const Card card(176);
    EXPECT_TRUE(card.has_only(SMALL));
    EXPECT_TRUE(card.height_of_column() + 2 * 8 <= 176);
}

TEST(sensor_numbers_leave_the_dial_where_it_is_however_wide_they_are)
{
    for (int32_t height : { 176, 360 }) {
        Card card(height);
        const int32_t place = card.place_of_dial(0);
        for (float number : { -180.0f, -144.8f, -100.0f, 11.1f, 180.0f }) {
            EXPECT_EQ(card.place_of_dial(number), place);
            EXPECT_TRUE(card.has_whole_numbers());
        }
    }
}
#endif
