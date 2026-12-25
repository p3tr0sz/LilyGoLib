#if defined(LVGL_HOST_TEST)
/**
 * @file  keyboard_test.cpp
 * @brief The keyboard on the screen and the card being typed into: above everything while it shows, and gone with
 *        the page they were made on.
 */
#include "scripted_screen.h"
#include "tools/host_test.h"
#include "ui_kit/keyboard.h"
#include "ui_kit/widget_life.h"

#include <string.h>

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
        lv_group_set_default(ScriptedScreen::get().group);      /* as in the firmware, all that follows is in it */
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
        lv_group_set_default(nullptr);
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

    /* Another field, on a card of its own. The keyboard shows while it has the focus. */
    lv_obj_t *add_field(lv_obj_t *parent)
    {
        lv_obj_t *added = lv_textarea_create(lv_obj_create(parent));
        lv_obj_add_event_cb(added, follow_focus_cb, LV_EVENT_FOCUSED, this);
        lv_obj_add_event_cb(added, follow_focus_cb, LV_EVENT_DEFOCUSED, this);
        return added;
    }

    void focus(lv_obj_t *added)
    {
        lv_group_focus_obj(added);
        EXPECT_TRUE(lv_obj_get_parent(lv_obj_get_parent(added)) == lv_layer_top());
    }

    /* As LVGL does it at the end of a tap on the key. */
    void tap_key(const char *label)
    {
        uint32_t key = 0;
        while (strcmp(lv_buttonmatrix_get_button_text(keyboard, key), label) != 0) key++;
        lv_buttonmatrix_set_selected_button(keyboard, key);
        lv_obj_send_event(keyboard, LV_EVENT_VALUE_CHANGED, nullptr);
    }

    void expect_only_the_keyboard_on_top()
    {
        EXPECT_EQ(on_top_layer(), others_ + 1);
        EXPECT_TRUE(lv_obj_get_parent(keyboard) == lv_layer_top());
    }

    static void remove(lv_obj_t *&widget)
    {
        if (widget) lv_obj_delete(widget);
        widget = nullptr;
    }

    lv_obj_t *page, *card, *field, *keyboard = nullptr;
    ui_soft_keyboard_lift_t lift{};

private:
    static void follow_focus_cb(lv_event_t *event)
    {
        TypingPage &typing = *static_cast<TypingPage *>(lv_event_get_user_data(event));
        lv_obj_t *focused = lv_event_get_target_obj(event);
        if (lv_event_get_code(event) == LV_EVENT_DEFOCUSED) typing.hide();
        else ui_soft_keyboard_show(typing.keyboard, focused, lv_obj_get_parent(focused), &typing.lift);
    }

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
    EXPECT_TRUE(ui_exists(typing.keyboard));
    TypingPage::remove(typing.keyboard);
}

TEST(keyboard_goes_up_and_down_inside_one_event_of_the_card)
{
    TypingPage typing;
    lv_obj_add_event_cb(typing.card, [](lv_event_t *event) {
        TypingPage &typing = *static_cast<TypingPage *>(lv_event_get_user_data(event));
        for (int i = 0; i < 3; i++) {
            typing.show();
            typing.hide();
        }
        EXPECT_TRUE(lv_obj_get_parent(typing.card) == typing.page);
        typing.show();
    }, LV_EVENT_CLICKED, &typing);
    lv_obj_send_event(typing.card, LV_EVENT_CLICKED, nullptr);
    EXPECT_TRUE(lv_obj_get_parent(typing.card) == lv_layer_top());
    typing.hide();
    EXPECT_TRUE(lv_obj_get_parent(typing.card) == typing.page);
    EXPECT_EQ(lv_obj_get_index(typing.card), 1);
}

/* While LVGL deletes the field that has the focus, it gives the focus to the one that was made before it. */
TEST(keyboard_does_not_lift_a_card_off_a_list_that_is_being_deleted)
{
    TypingPage typing;
    lv_obj_t *list = lv_obj_create(typing.page);
    typing.add_field(list);
    typing.focus(typing.add_field(list));
    lv_obj_delete(list);
    typing.expect_only_the_keyboard_on_top();
}

/* The second list is not being deleted yet when its field gets the focus, only the box around both is. */
TEST(keyboard_does_not_lift_a_card_off_a_list_that_is_deleted_next)
{
    TypingPage typing;
    lv_obj_t *box = lv_obj_create(typing.page), *first_list = lv_obj_create(box);
    typing.add_field(lv_obj_create(box));
    typing.focus(typing.add_field(first_list));
    lv_obj_delete(box);
    typing.expect_only_the_keyboard_on_top();
}

TEST(keyboard_deleted_with_the_fields_does_not_show_for_the_next_one)
{
    TypingPage typing;
    lv_obj_t *box = lv_obj_create(typing.page);
    typing.make_keyboard(box);
    typing.add_field(box);
    typing.focus(typing.add_field(box));
    lv_obj_delete(box);
}

/* A tap on a key gives the keyboard the focus. */
TEST(keyboard_deleted_with_the_focus_does_not_show_for_the_next_field)
{
    TypingPage typing;
    lv_obj_t *next = typing.add_field(typing.page);
    typing.make_keyboard(typing.page);
    typing.show();
    lv_group_focus_obj(typing.keyboard);
    TypingPage::remove(typing.keyboard);
    EXPECT_TRUE(lv_group_get_focused(ScriptedScreen::get().group) == next);
    EXPECT_TRUE(lv_obj_get_parent(lv_obj_get_parent(next)) == typing.page);
    typing.hide();
}

TEST(keyboard_types_into_nothing_once_the_field_is_deleted)
{
    TypingPage typing;
    typing.show();
    typing.tap_key("q");
    EXPECT_STREQ(lv_textarea_get_text(typing.field), "q");
    TypingPage::remove(typing.card);
    typing.tap_key("w");
    EXPECT_TRUE(lv_keyboard_get_textarea(typing.keyboard) == nullptr);
}

TEST(keyboard_is_told_ready_and_deletes_the_field)
{
    TypingPage typing;
    lv_obj_t *list = lv_obj_create(typing.page);
    lv_obj_set_parent(typing.card, list);
    typing.show();
    lv_obj_add_event_cb(typing.keyboard, [](lv_event_t *event) {
        lv_obj_delete(static_cast<lv_obj_t *>(lv_event_get_user_data(event)));
    }, LV_EVENT_READY, list);
    typing.tap_key(LV_SYMBOL_OK);
    typing.expect_only_the_keyboard_on_top();
}

TEST(keyboard_that_the_app_gave_another_field_keeps_that_one)
{
    TypingPage typing;
    lv_obj_t *other = lv_textarea_create(typing.page);
    typing.show();
    lv_keyboard_set_textarea(typing.keyboard, other);
    TypingPage::remove(typing.card);
    EXPECT_TRUE(lv_keyboard_get_textarea(typing.keyboard) == other);
}

TEST(keyboard_deleted_after_the_app_gave_it_another_field)
{
    TypingPage typing;
    lv_obj_t *other = lv_textarea_create(typing.page);
    typing.show();
    lv_keyboard_set_textarea(typing.keyboard, other);
    TypingPage::remove(typing.keyboard);
}
#endif /* LVGL_HOST_TEST */
