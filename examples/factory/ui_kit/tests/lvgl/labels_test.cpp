#if defined(LVGL_HOST_TEST)
/**
 * @file  labels_test.cpp
 * @brief Captions, notes, and texts that are set only when they change.
 */
#include "scripted_screen.h"
#include "tools/host_test.h"
#include "ui_kit/fonts.h"
#include "ui_kit/labels.h"
#include "ui_kit/theme.h"

static constexpr const char *LONG_TEXT =
    "A text that is far too long for one line of a watch, so that it has to go on below on a second one, or a third.";

struct OnScreen {
    lv_obj_t *box;

    OnScreen()
    {
        ScriptedScreen::get();
        box = lv_obj_create(lv_screen_active());
        lv_obj_set_size(box, 300, 400);
    }
    ~OnScreen() { lv_obj_delete(box); }

    /* Whether it is drawn again, which LVGL does for every text a label is given. */
    static bool is_drawn_again(lv_obj_t *label, const char *text)
    {
        bool is_drawn = false;
        ScriptedScreen::get().run(100);
        const auto note = [](lv_event_t *event) { *static_cast<bool *>(lv_event_get_user_data(event)) = true; };
        lv_obj_add_event_cb(label, note, LV_EVENT_DRAW_MAIN, &is_drawn);
        ui_label_set_text_if_changed(label, text);
        ScriptedScreen::get().run(100);
        lv_obj_remove_event_cb_with_user_data(label, note, &is_drawn);
        return is_drawn;
    }
};

static int32_t height_of(lv_obj_t *label)
{
    lv_obj_update_layout(label);
    return lv_obj_get_height(label);
}

TEST(caption_is_grey_and_stays_on_one_line)
{
    OnScreen screen;
    lv_obj_t *caption = ui_create_caption(screen.box, LONG_TEXT);
    EXPECT_STREQ(lv_label_get_text(caption), LONG_TEXT);
    EXPECT_TRUE(lv_color_eq(lv_obj_get_style_text_color(caption, LV_PART_MAIN), UI_COLOR_TEXT_SECONDARY));
    EXPECT_TRUE(lv_obj_get_style_text_font(caption, LV_PART_MAIN) == ui_caption_font());
    EXPECT_EQ(height_of(caption), lv_font_get_line_height(ui_caption_font()));
}

TEST(note_goes_on_over_several_lines_within_its_parent)
{
    OnScreen screen;
    lv_obj_t *note = ui_create_note(screen.box, LONG_TEXT);
    EXPECT_TRUE(height_of(note) >= 2 * lv_font_get_line_height(ui_caption_font()));
    EXPECT_EQ(lv_obj_get_width(note), lv_obj_get_content_width(screen.box));
}

TEST(label_set_to_the_text_it_has_is_left_alone)
{
    OnScreen screen;
    lv_obj_t *label = ui_create_caption(screen.box, "same");
    EXPECT_FALSE(screen.is_drawn_again(label, "same"));
    EXPECT_TRUE(screen.is_drawn_again(label, "a longer text"));
    EXPECT_STREQ(lv_label_get_text(label), "a longer text");
    EXPECT_FALSE(screen.is_drawn_again(label, "a longer text"));
}

TEST(label_can_be_emptied_and_filled_again)
{
    OnScreen screen;
    lv_obj_t *label = ui_create_caption(screen.box, "text");
    ui_label_set_text_if_changed(label, "");
    EXPECT_STREQ(lv_label_get_text(label), "");
    EXPECT_FALSE(screen.is_drawn_again(label, ""));
    ui_label_set_text_if_changed(label, LONG_TEXT);
    EXPECT_STREQ(lv_label_get_text(label), LONG_TEXT);
}

/* The text of the label itself, given back to it. */
TEST(label_set_to_its_own_text_keeps_it)
{
    OnScreen screen;
    lv_obj_t *label = ui_create_caption(screen.box, "own");
    ui_label_set_text_if_changed(label, lv_label_get_text(label));
    EXPECT_STREQ(lv_label_get_text(label), "own");
}
#endif /* LVGL_HOST_TEST */
