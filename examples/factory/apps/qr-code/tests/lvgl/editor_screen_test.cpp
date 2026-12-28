#if defined(LVGL_HOST_TEST)
/**
 * @file  editor_screen_test.cpp
 * @brief The screen with the text field, on LVGL's own events: what it shows, and that nothing of it is
 *        called or left behind once it is closed, whatever it was doing. No simulator has this screen
 *        together with a way to operate it.
 */
#include "open_screen.h"
#include "tools/host_test.h"
#include "ui_kit/keyboard.h"
#include "ui_kit/tests/lvgl/board_of_test.h"

using namespace qr_code;

namespace {

/* Its screen is for all boards but the Ultra; this one has touch, so also the keyboard on the screen. */
class OpenEditor : MadeFor<Board::S3>, public OpenScreen {
public:
    OpenEditor() : OpenScreen(create_editor_screen, FakeWatch()) {}

    void type_and_update(const char *text)
    {
        lv_textarea_set_text(field(), text);
        lv_obj_send_event(part(&lv_button_class), LV_EVENT_CLICKED, nullptr);
    }

    void tap_field()
    {
        lv_group_focus_obj(field());
        lv_obj_send_event(field(), LV_EVENT_CLICKED, nullptr);
        run(50);
    }

    void edit_field()
    {
        lv_group_focus_obj(field());
        lv_group_set_editing(group(), true);
        lv_obj_send_event(field(), LV_EVENT_FOCUSED, nullptr);
    }

    lv_obj_t *field() { return part(&lv_textarea_class); }
    lv_obj_t *touch_keyboard() { return find_widget(lv_screen_active(), &lv_keyboard_class); }
    bool is_touch_keyboard_shown() { return !lv_obj_has_flag(touch_keyboard(), LV_OBJ_FLAG_HIDDEN); }
    std::string text() { return lv_textarea_get_text(field()); }
};

template <typename Prepare> void expect_closes_properly(Prepare prepare)
{
    EXPECT_TRUE(closes_properly<OpenEditor>(prepare));
    EXPECT_FALSE(are_keys_on());
}

}   // namespace

TEST(qr_editor_starts_with_the_device)
{
    OpenEditor editor;
    EXPECT_EQ(editor.text(), "Device:Watch\nMAC:00:00:00:00:00:00");
    EXPECT_EQ(editor.status(), "QR updated.");
    EXPECT_FALSE(editor.is_touch_keyboard_shown());
}

TEST(qr_editor_puts_the_picked_template_into_the_field)
{
    OpenEditor editor;
    editor.watch.stand_at(1, 2);
    editor.pick(WIFI);
    EXPECT_EQ(editor.text(), "WiFi is not connected");
    editor.pick(POSITION);
    EXPECT_EQ(editor.text(), "geo:1.000000,2.000000");
}

TEST(qr_editor_custom_keeps_the_updated_text)
{
    OpenEditor editor;
    editor.type_and_update("typed");
    EXPECT_EQ(editor.status(), "QR updated.");
    editor.pick(CUSTOM);
    EXPECT_EQ(editor.text(), "typed");
}

TEST(qr_editor_says_when_the_text_is_empty_and_custom_then_has_the_web_address)
{
    OpenEditor editor;
    editor.type_and_update("");
    EXPECT_EQ(editor.status(), "Content is empty.");
    editor.pick(CUSTOM);
    EXPECT_EQ(editor.text(), "https://www.lilygo.cc");
}

TEST(qr_editor_makes_a_code_of_the_whole_field_but_custom_keeps_255_bytes_of_it)
{
    std::string accented;
    for (int i = 0; i < 255; i++) accented += "\xE2\x82\xAC";      /* the field counts characters */
    OpenEditor editor;
    editor.type_and_update(accented.c_str());
    EXPECT_EQ(editor.text(), accented);
    EXPECT_EQ(editor.status(), "QR updated.");
    editor.pick(CUSTOM);
    EXPECT_EQ(editor.text(), accented.substr(0, 255));
}

TEST(qr_editor_shows_the_touch_keyboard_until_typing_ends)
{
    OpenEditor editor;
    editor.tap_field();
    EXPECT_TRUE(editor.is_touch_keyboard_shown());
    lv_textarea_set_text(editor.field(), "");
    lv_obj_send_event(editor.field(), LV_EVENT_READY, nullptr);
    EXPECT_FALSE(editor.is_touch_keyboard_shown());
    EXPECT_TRUE(lv_keyboard_get_textarea(editor.touch_keyboard()) == nullptr);
    EXPECT_EQ(editor.status(), "Content is empty.");
}

TEST(qr_editor_takes_over_the_text_when_the_focus_leaves_the_field)
{
    OpenEditor editor;
    editor.tap_field();
    lv_textarea_set_text(editor.field(), "typed");
    lv_group_focus_obj(editor.templates());
    EXPECT_FALSE(editor.is_touch_keyboard_shown());
    editor.pick(CUSTOM);
    EXPECT_EQ(editor.text(), "typed");
}

TEST(qr_editor_has_the_keys_on_only_while_editing)
{
    OpenEditor editor;
    EXPECT_FALSE(are_keys_on());
    editor.edit_field();
    EXPECT_TRUE(are_keys_on());
    lv_obj_send_event(editor.field(), LV_EVENT_CLICKED, nullptr);
    EXPECT_FALSE(are_keys_on());
    EXPECT_FALSE(lv_group_get_editing(editor.group()));
}

TEST(qr_editor_never_built_closes_and_turns_the_keys_off)
{
    enable_keyboard();
    FakeWatch watch;
    create_editor_screen(watch).reset();
    EXPECT_FALSE(are_keys_on());
}

TEST(qr_editor_closes_properly_just_opened)
{
    expect_closes_properly([](OpenEditor &) {});
}

TEST(qr_editor_closes_properly_after_an_error)
{
    expect_closes_properly([](OpenEditor &editor) { editor.type_and_update(""); });
}

TEST(qr_editor_closes_properly_with_the_touch_keyboard_open)
{
    expect_closes_properly([](OpenEditor &editor) { editor.tap_field(); });
}

TEST(qr_editor_closes_properly_while_the_field_is_edited)
{
    expect_closes_properly([](OpenEditor &editor) { editor.edit_field(); });
}

TEST(qr_editor_closes_properly_with_the_list_open)
{
    expect_closes_properly([](OpenEditor &editor) { lv_dropdown_open(editor.templates()); });
}
#endif
