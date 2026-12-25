#if defined(LVGL_HOST_TEST)
/**
 * @file  keyboard_test.cpp
 * @brief The keyboard on the screen and the card being typed into: above everything while it shows, and gone with
 *        the page they were made on.
 */
#include "scripted_screen.h"
#include "tools/host_test.h"
#include "ui_kit/keyboard.h"

static bool s_has_keys = false;
bool ui_soft_keyboard_should_open() { return !s_has_keys; }

static uint32_t on_top_layer()
{
    ScriptedScreen::get();
    return lv_obj_get_child_count(lv_layer_top());
}

/* A page with a card, in it a field, and a keyboard on the page. Nothing may be left on the top layer. */
class TypingPage {
public:
    TypingPage() : others_(on_top_layer())
    {
        page = lv_obj_create(lv_screen_active());
        lv_obj_create(page);
        card = lv_obj_create(page);
        lv_obj_create(page);
        field = lv_textarea_create(card);
        make_keyboard(page);
    }
    ~TypingPage()
    {
        remove(page);
        EXPECT_EQ(on_top_layer(), others_);
    }

    void make_keyboard(lv_obj_t *parent)
    {
        if (keyboard) lv_obj_delete(keyboard);
        keyboard = lv_keyboard_create(parent);
        lv_obj_add_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
    }

    void show() { ui_soft_keyboard_show(keyboard, field, card, &lift); }
    void hide() { ui_soft_keyboard_hide(keyboard, &lift); }

    static void remove(lv_obj_t *&widget)
    {
        if (widget) lv_obj_delete(widget);
        widget = nullptr;
    }

    lv_obj_t *page, *card, *field, *keyboard = nullptr;
    ui_soft_keyboard_lift_t lift{};

private:
    const uint32_t others_;
};

TEST(keyboard_and_card_are_above_everything_while_it_shows)
{
    TypingPage typing;
    typing.show();
    EXPECT_FALSE(lv_obj_has_flag(typing.keyboard, LV_OBJ_FLAG_HIDDEN));
    EXPECT_TRUE(lv_keyboard_get_textarea(typing.keyboard) == typing.field);
    EXPECT_TRUE(lv_obj_get_parent(typing.keyboard) == lv_layer_top());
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

TEST(keyboard_goes_with_its_page_however_often_it_was_shown)
{
    TypingPage typing;
    for (int i = 0; i < 3; i++) {
        typing.show();
        typing.show();
        typing.hide();
        typing.hide();
    }
    EXPECT_EQ(lv_obj_get_index(typing.card), 1);
}

TEST(keyboard_and_card_go_with_their_page_while_it_shows)
{
    TypingPage typing;
    typing.show();
    TypingPage::remove(typing.page);
    typing.hide();                  /* too late, which does no harm */
}

TEST(keyboard_made_on_the_card_goes_with_the_page_too)
{
    TypingPage typing;
    typing.make_keyboard(typing.card);
    typing.show();
}

TEST(keyboard_deleted_before_its_page)
{
    TypingPage typing;
    typing.show();
    TypingPage::remove(typing.keyboard);
    typing.hide();
    EXPECT_TRUE(lv_obj_get_parent(typing.card) == typing.page);
}

TEST(keyboard_shows_while_the_card_is_deleted)
{
    TypingPage typing;
    typing.show();
    TypingPage::remove(typing.card);
    typing.hide();
}

TEST(keyboard_of_another_field_shows_while_the_first_one_does)
{
    TypingPage typing;
    typing.show();
    lv_obj_t *second_card = lv_obj_create(typing.page), *second_keyboard = lv_keyboard_create(typing.page);
    lv_obj_t *second_field = lv_textarea_create(second_card);
    ui_soft_keyboard_show(second_keyboard, second_field, second_card, &typing.lift);
    EXPECT_TRUE(lv_obj_get_parent(typing.card) == typing.page);
    EXPECT_TRUE(lv_obj_get_parent(second_card) == lv_layer_top());
}

/* As the Wi-Fi and LoRa screens do it, which delete it themselves. */
TEST(keyboard_made_on_the_top_layer_stays_until_it_is_deleted)
{
    TypingPage typing;
    typing.make_keyboard(lv_layer_top());
    typing.show();
    typing.hide();
    TypingPage::remove(typing.page);
    EXPECT_TRUE(lv_obj_is_valid(typing.keyboard));
    TypingPage::remove(typing.keyboard);
}
#endif /* LVGL_HOST_TEST */
