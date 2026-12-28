#if defined(LVGL_HOST_TEST)
/**
 * @file  ring_page_look_test.cpp
 * @brief What the page takes from ui_kit/: the fonts of the board and two pills, of which only Stop has the accent.
 */
#include "ringing_watch.h"

#include "ui_kit/fonts.h"
#include "ui_kit/theme.h"

namespace {

/* Copies: fonts are told apart by their address. */
const lv_font_t SYMBOL_FONT = *LV_FONT_DEFAULT, CLOCK_FONT = *LV_FONT_DEFAULT;

class BoardWithFonts {
public:
    BoardWithFonts()
    {
        UiFonts fonts = ALL_THE_SAME;
        fonts.symbol = &SYMBOL_FONT;
        fonts.clock = &CLOCK_FONT;
        ui_set_fonts(fonts);
    }
    ~BoardWithFonts() { ui_set_fonts(ALL_THE_SAME); }
    BoardWithFonts(const BoardWithFonts &) = delete;
    BoardWithFonts &operator=(const BoardWithFonts &) = delete;

private:
    static constexpr UiFonts ALL_THE_SAME = { LV_FONT_DEFAULT, LV_FONT_DEFAULT, LV_FONT_DEFAULT,
                                              LV_FONT_DEFAULT, LV_FONT_DEFAULT, LV_FONT_DEFAULT,
                                              LV_FONT_DEFAULT, LV_FONT_DEFAULT, LV_FONT_DEFAULT };
};

lv_obj_t *label_saying(lv_obj_t *parent, const char *text)
{
    for (uint32_t i = 0; i < lv_obj_get_child_count(parent); i++) {
        lv_obj_t *child = lv_obj_get_child(parent, static_cast<int32_t>(i));
        if (lv_obj_check_type(child, &lv_label_class) && std::string(lv_label_get_text(child)) == text) return child;
        if (lv_obj_t *found = label_saying(child, text)) return found;
    }
    return nullptr;
}

const lv_font_t *font_of(const char *text)
{
    lv_obj_t *label = label_saying(lv_layer_top(), text);
    EXPECT_TRUE(label != nullptr);
    return label ? lv_obj_get_style_text_font(label, LV_PART_MAIN) : nullptr;
}

lv_color_t colour_of(const char *button)
{
    return lv_obj_get_style_bg_color(button_saying(lv_layer_top(), button), LV_PART_MAIN);
}

void ring_an_alarm(RingingWatch &watch)
{
    watch.alarms().write(0, once(7, 1));
    watch.run(61 * 1000);
}

}   // namespace

TEST(ring_page_takes_the_fonts_of_the_board)
{
    BoardWithFonts board;
    RingingWatch watch;
    ring_an_alarm(watch);
    EXPECT_TRUE(font_of(LV_SYMBOL_BELL) == &SYMBOL_FONT);
    EXPECT_TRUE(font_of("07:01") == &CLOCK_FONT);
}

TEST(ring_page_has_pills_for_a_sleepy_finger_between_its_margins)
{
    RingingWatch watch;
    ring_an_alarm(watch);
    for (const char *text : { "Snooze 9 min", "Stop" }) {
        lv_obj_t *button = button_saying(lv_layer_top(), text);
        lv_area_t place;
        lv_obj_get_coords(button, &place);
        EXPECT_TRUE(lv_obj_get_height(button) >= 82);
        EXPECT_TRUE(place.x1 >= 24 && place.x2 < lv_display_get_horizontal_resolution(nullptr) - 24);
        EXPECT_TRUE(place.y2 < lv_display_get_vertical_resolution(nullptr));
    }
}

TEST(ring_page_gives_the_accent_to_stop_alone)
{
    RingingWatch watch;
    ring_an_alarm(watch);
    EXPECT_TRUE(lv_color_eq(colour_of("Stop"), UI_COLOR_ACCENT));
    EXPECT_TRUE(lv_color_eq(colour_of("Snooze 9 min"), UI_COLOR_CARD_BG));
}
#endif /* LVGL_HOST_TEST */
