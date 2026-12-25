#if defined(LVGL_HOST_TEST)
/**
 * @file  editor_screen_test.cpp
 * @brief The screen with the text field, on LVGL's own events: what it shows, and that nothing of it is
 *        called or left behind once it is closed, whatever it was doing. No simulator has this screen
 *        together with a way to operate it.
 */
#include "plain_widgets.h"

#include "apps/qr-code/tests/fake_watch.h"
#include "apps/qr-code/ui/screens.h"
#include "tools/host_test.h"
#include "ui_kit/page.h"
#include "ui_kit/tests/lvgl/scripted_screen.h"

namespace {

enum Row { DEVICE, WIFI, POSITION, CUSTOM };

lv_obj_t *find(lv_obj_t *object, const lv_obj_class_t *kind)
{
    if (lv_obj_check_type(object, kind)) return object;
    for (uint32_t i = 0; i < lv_obj_get_child_count(object); i++) {
        if (lv_obj_t *found = find(lv_obj_get_child(object, i), kind)) return found;
    }
    return nullptr;
}

/* Opens and closes the screen in the order of the shell: focus, the app, the page. */
class OpenEditor {
public:
    OpenEditor()
    {
        lv_group_set_default(screen_.group);
        page_ = lv_obj_create(lv_screen_active());
        app_ = create_editor_screen(watch);
        app_->build(page_);
        screen_.run(50);
    }

    ~OpenEditor()
    {
        close();
        lv_group_set_default(nullptr);
    }

    void close()
    {
        if (!app_) return;
        ui_release_app_page(page_);
        app_.reset();
        lv_obj_delete(page_);
        screen_.run(500);
    }

    void pick(Row row)
    {
        lv_dropdown_set_selected(templates(), row);
        lv_obj_send_event(templates(), LV_EVENT_VALUE_CHANGED, nullptr);
    }

    void type_and_update(const char *text)
    {
        lv_textarea_set_text(field(), text);
        lv_obj_send_event(find(page_, &lv_button_class), LV_EVENT_CLICKED, nullptr);
    }

    void tap_field()
    {
        lv_group_focus_obj(field());
        lv_obj_send_event(field(), LV_EVENT_CLICKED, nullptr);
        screen_.run(50);
    }

    void edit_field()
    {
        lv_group_focus_obj(field());
        lv_group_set_editing(screen_.group, true);
        lv_obj_send_event(field(), LV_EVENT_FOCUSED, nullptr);
    }

    lv_obj_t *field() { return find(page_, &lv_textarea_class); }
    lv_obj_t *templates() { return find(page_, &lv_dropdown_class); }
    std::string text() { return lv_textarea_get_text(field()); }

    /* Under the code, in the first card. */
    std::string status() { return lv_label_get_text(lv_obj_get_child(lv_obj_get_child(page_, 0), -1)); }

    bool is_touch_keyboard_shown()
    {
        return !lv_obj_has_flag(find(lv_screen_active(), &lv_keyboard_class), LV_OBJ_FLAG_HIDDEN);
    }

    FakeWatch watch;

private:
    ScriptedScreen &screen_ = ScriptedScreen::get();
    lv_obj_t *page_ = nullptr;
    std::unique_ptr<AppScreen> app_;
};

/* The address sanitizer sees every call into a screen that is gone. */
template <typename Prepare> void expect_closes_properly(Prepare prepare)
{
    const uint32_t before = lv_obj_get_child_count(lv_screen_active());
    for (int round = 0; round < 20; round++) {
        OpenEditor editor;
        prepare(editor);
        editor.close();
        editor.close();
        EXPECT_EQ(lv_obj_get_child_count(lv_screen_active()), before);
        EXPECT_FALSE(are_keys_on());
    }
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
    EXPECT_EQ(editor.status(), "Content is empty.");
}

TEST(qr_editor_has_the_keys_on_only_while_editing)
{
    OpenEditor editor;
    EXPECT_FALSE(are_keys_on());
    editor.edit_field();
    EXPECT_TRUE(are_keys_on());
    lv_obj_send_event(editor.field(), LV_EVENT_CLICKED, nullptr);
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

TEST(qr_editor_closes_properly_when_it_was_never_built)
{
    FakeWatch watch;
    create_editor_screen(watch).reset();
    EXPECT_FALSE(are_keys_on());
}
#endif
