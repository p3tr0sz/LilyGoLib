#if defined(LVGL_HOST_TEST)
/**
 * @file  buttons_test.cpp
 * @brief Pills and round buttons: what they look like in each state, and that they give the callback its user data.
 */
#include "app_page.h"
#include "tools/host_test.h"
#include "ui_kit/cards.h"
#include "ui_kit/fonts.h"
#include "ui_kit/pills.h"
#include "ui_kit/round_button.h"
#include "ui_kit/theme.h"

static bool is_same(lv_color_t a, lv_color_t b) { return lv_color_eq(a, b); }
static lv_color_t fill_of(lv_obj_t *widget) { return lv_obj_get_style_bg_color(widget, LV_PART_MAIN); }
static lv_color_t ink_of(lv_obj_t *widget) { return lv_obj_get_style_text_color(widget, LV_PART_MAIN); }

static void count_cb(lv_event_t *event) { ++*static_cast<int *>(lv_event_get_user_data(event)); }

static void tap(AppPage &app, lv_obj_t *widget)
{
    lv_obj_update_layout(widget);
    lv_area_t area;
    lv_obj_get_coords(widget, &area);
    app.screen.press(app.screen.finger, (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2);
    app.screen.lift(app.screen.finger);
}

TEST(pill_has_its_verb_dark_on_the_accent_and_answers_a_tap)
{
    AppPage app;
    int taps = 0;
    lv_obj_t *card = ui_create_card(app.content, nullptr);
    lv_obj_t *pill = ui_create_action_pill(card, "Start", count_cb, &taps);
    lv_obj_t *label = lv_obj_get_child(pill, 0);
    EXPECT_STREQ(lv_label_get_text(label), "Start");
    EXPECT_TRUE(is_same(fill_of(pill), UI_COLOR_ACCENT) && is_same(ink_of(label), lv_color_black()));
    EXPECT_TRUE(lv_obj_get_parent(lv_obj_get_parent(pill)) == card);
    EXPECT_TRUE(lv_obj_get_group(pill) == nullptr);
    tap(app, pill);
    EXPECT_EQ(taps, 1);
}

TEST(pill_that_is_off_is_grey_and_silent)
{
    AppPage app;
    int taps = 0;
    lv_obj_t *pill = ui_create_action_pill(ui_create_card(app.content, nullptr), "Start", count_cb, &taps);
    lv_obj_add_state(pill, LV_STATE_DISABLED);
    app.screen.run(500);                                /* the look of LVGL's own theme fades */
    EXPECT_TRUE(is_same(fill_of(pill), UI_COLOR_CARD_FOCUS));
    EXPECT_TRUE(is_same(ink_of(lv_obj_get_child(pill, 0)), UI_COLOR_TEXT_SECONDARY));
    tap(app, pill);
    EXPECT_EQ(taps, 0);
}

TEST(pill_keeps_a_long_verb_inside)
{
    AppPage app;
    lv_obj_t *pill = ui_create_action_pill(ui_create_card(app.content, nullptr),
                                           "Start all of this at once and then do not stop before it is finished", nullptr, nullptr);
    lv_obj_update_layout(pill);
    EXPECT_TRUE(lv_obj_get_width(lv_obj_get_child(pill, 0)) <= lv_obj_get_content_width(pill));
}

TEST(pill_with_a_symbol_is_one_too)
{
    AppPage app;
    lv_obj_t *pill = ui_create_icon_pill(app.content, LV_SYMBOL_OK, nullptr, nullptr);
    EXPECT_STREQ(lv_label_get_text(lv_obj_get_child(pill, 0)), LV_SYMBOL_OK);
    lv_obj_update_layout(pill);
    EXPECT_EQ(lv_obj_get_height(pill), 82);
}

TEST(round_button_is_round_and_answers_a_tap)
{
    AppPage app;
    int taps = 0;
    lv_obj_t *button = ui_create_round_button(app.content, 96, RoundButton::Main, count_cb, &taps);
    ui_add_button_text(button, LV_SYMBOL_PLAY, ui_symbol_font());
    lv_obj_update_layout(button);
    EXPECT_EQ(lv_obj_get_width(button), 96);
    EXPECT_EQ(lv_obj_get_height(button), 96);
    tap(app, button);
    EXPECT_EQ(taps, 1);
    EXPECT_TRUE(lv_obj_get_group(button) == nullptr);
}

/* An icon of one point. */
static const uint8_t FULL = 0xFF;
static const lv_image_dsc_t DOT = { { LV_IMAGE_HEADER_MAGIC, LV_COLOR_FORMAT_A8, 0, 1, 1, 1, 0 }, 1, &FULL, nullptr, nullptr };

static void expect_look(RoundButton kind, lv_color_t fill, lv_color_t pressed, lv_color_t ink)
{
    AppPage app;
    lv_obj_t *button = ui_create_round_button(app.content, 96, kind, nullptr, nullptr);
    lv_obj_t *text = ui_add_button_text(button, "5\nmin", ui_button_font());
    lv_obj_t *icon = ui_add_button_icon(button, &DOT);
    EXPECT_TRUE(is_same(fill_of(button), fill) && is_same(ink_of(text), ink));
    EXPECT_TRUE(is_same(lv_obj_get_style_image_recolor(icon, LV_PART_MAIN), ink));
    lv_obj_add_state(button, LV_STATE_PRESSED);
    app.screen.run(500);
    EXPECT_TRUE(is_same(fill_of(button), pressed));
}

TEST(round_button_for_the_main_thing_is_black_on_the_accent)
{
    expect_look(RoundButton::Main, UI_COLOR_ACCENT, UI_COLOR_ACCENT_DIM, lv_color_black());
}

TEST(round_button_for_the_other_thing_is_white_on_grey)
{
    expect_look(RoundButton::Quiet, UI_COLOR_CARD_BG, UI_COLOR_CARD_FOCUS, UI_COLOR_TEXT_PRIMARY);
}

TEST(round_button_that_is_idle_is_dim_with_its_text_and_silent)
{
    AppPage app;
    int taps = 0;
    lv_obj_t *button = ui_create_round_button(app.content, 96, RoundButton::Quiet, count_cb, &taps);
    lv_obj_t *text = ui_add_button_text(button, "Lap", ui_button_font());
    ui_round_button_set_idle(button, true);
    tap(app, button);
    EXPECT_EQ(taps, 0);
    app.screen.run(500);
    EXPECT_EQ(lv_obj_get_style_bg_opa(button, LV_PART_MAIN), LV_OPA_40);
    EXPECT_EQ(lv_obj_get_style_text_opa(text, LV_PART_MAIN), LV_OPA_40);
    ui_round_button_set_idle(button, false);
    tap(app, button);
    EXPECT_EQ(taps, 1);
    app.screen.run(500);
    EXPECT_EQ(lv_obj_get_style_text_opa(text, LV_PART_MAIN), LV_OPA_COVER);
}
/* A screen may set the button idle before it has all its parts. */
TEST(round_button_that_is_idle_dims_what_is_put_on_it_later)
{
    AppPage app;
    lv_obj_t *button = ui_create_round_button(app.content, 96, RoundButton::Quiet, nullptr, nullptr);
    ui_round_button_set_idle(button, true);
    lv_obj_t *text = ui_add_button_text(button, "Lap", ui_button_font());
    lv_obj_t *icon = ui_add_button_icon(button, &DOT);
    app.screen.run(500);
    EXPECT_EQ(lv_obj_get_style_text_opa(text, LV_PART_MAIN), LV_OPA_40);
    EXPECT_EQ(lv_obj_get_style_image_opa(icon, LV_PART_MAIN), LV_OPA_40);
    ui_round_button_set_idle(button, false);
    app.screen.run(500);
    EXPECT_EQ(lv_obj_get_style_text_opa(text, LV_PART_MAIN), LV_OPA_COVER);
    EXPECT_EQ(lv_obj_get_style_image_opa(icon, LV_PART_MAIN), LV_OPA_COVER);
}
#endif /* LVGL_HOST_TEST */
