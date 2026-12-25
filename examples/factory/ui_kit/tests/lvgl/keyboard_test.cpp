#if defined(LVGL_HOST_TEST)
/**
 * @file  keyboard_test.cpp
 * @brief The keyboard on the screen and the card being typed into: above everything while it shows.
 */
#include "scripted_screen.h"
#include "tools/host_test.h"
#include "ui_kit/keyboard.h"

static bool s_has_keys = false;
bool ui_soft_keyboard_should_open() { return !s_has_keys; }

/* A page with a card, in it a field, and a keyboard made on the top layer, as the Wi-Fi and LoRa screens do it. */
class TypingPage {
public:
    TypingPage()
    {
        ScriptedScreen::get();
        page = lv_obj_create(lv_screen_active());
        lv_obj_create(page);
        card = lv_obj_create(page);
        lv_obj_create(page);
        field = lv_textarea_create(card);
        keyboard = lv_keyboard_create(lv_layer_top());
        lv_obj_add_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
    }
    ~TypingPage()
    {
        lv_obj_delete(page);
        lv_obj_delete(keyboard);
    }

    void show() { ui_soft_keyboard_show(keyboard, field, card, &lift); }
    void hide() { ui_soft_keyboard_hide(keyboard, &lift); }

    lv_obj_t *page, *card, *field, *keyboard;
    ui_soft_keyboard_lift_t lift{};
};

TEST(keyboard_and_card_are_above_everything_while_it_shows)
{
    TypingPage typing;
    typing.show();
    EXPECT_FALSE(lv_obj_has_flag(typing.keyboard, LV_OBJ_FLAG_HIDDEN));
    EXPECT_TRUE(lv_keyboard_get_textarea(typing.keyboard) == typing.field);
    EXPECT_TRUE(lv_obj_get_parent(typing.card) == lv_layer_top());
    typing.hide();
    EXPECT_TRUE(lv_obj_has_flag(typing.keyboard, LV_OBJ_FLAG_HIDDEN));
    EXPECT_TRUE(lv_keyboard_get_textarea(typing.keyboard) == nullptr);
    EXPECT_TRUE(lv_obj_get_parent(typing.card) == typing.page);
    EXPECT_EQ(lv_obj_get_index(typing.card), 1);
}

TEST(keyboard_does_not_show_on_a_board_with_keys)
{
    TypingPage typing;
    s_has_keys = true;
    typing.show();
    s_has_keys = false;
    EXPECT_TRUE(lv_obj_has_flag(typing.keyboard, LV_OBJ_FLAG_HIDDEN));
    EXPECT_TRUE(lv_obj_get_parent(typing.card) == typing.page);
}
#endif /* LVGL_HOST_TEST */
