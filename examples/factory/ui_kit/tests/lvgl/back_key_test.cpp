#if defined(LVGL_HOST_TEST)
/**
 * @file  back_key_test.cpp
 * @brief Backspace and Escape as the way back of the Pager, on a page, over it, and on a message.
 */
#include "app_page.h"
#include "board_of_test.h"
#include "swiped_page.h"
#include "tools/host_test.h"
#include "ui_kit/key_holder.h"

#include <algorithm>

namespace {

void press_key(uint32_t key)
{
    ScriptedInput &keyboard = ScriptedScreen::get().keyboard;
    keyboard.key = key;
    ScriptedScreen::get().press(keyboard);
    ScriptedScreen::get().lift(keyboard);
    keyboard.key = LV_KEY_ENTER;
}

/* For the next test. */
void empty(lv_group_t *group)
{
    lv_group_remove_all_objs(group);
    lv_group_set_editing(group, false);
}

/* LVGL's field takes Escape for a letter. */
std::string letters_of(lv_obj_t *field)
{
    std::string text = lv_textarea_get_text(field);
    text.erase(std::remove(text.begin(), text.end(), LV_KEY_ESC), text.end());
    return text;
}

/* A page of the Pager, its button with the focus. */
struct OnPager {
    const OnBoard pager{ Board::Pager };
    ScriptedScreen &screen = ScriptedScreen::get();
    SwipedPage page;

    OnPager() { focus(page.button); }
    ~OnPager() { empty(screen.group); }
    void focus(lv_obj_t *widget)
    {
        lv_group_add_obj(screen.group, widget);
        lv_group_focus_obj(widget);
    }
};

}   // namespace

TEST(back_key_clicks_the_back_button_once_for_each_press)
{
    OnPager on;
    press_key(LV_KEY_BACKSPACE);
    EXPECT_EQ(on.page.times_back, 1);
    EXPECT_TRUE(on.page.asked_by == on.screen.keyboard.device);
    press_key(LV_KEY_ESC);
    EXPECT_EQ(on.page.times_back, 2);
    press_key('a');
    EXPECT_EQ(on.page.times_back, 2);
}

TEST(back_key_held_down_goes_back_once)
{
    OnPager on;
    on.screen.keyboard.key = LV_KEY_BACKSPACE;
    on.screen.press(on.screen.keyboard);
    on.screen.run(2000);
    on.screen.lift(on.screen.keyboard);
    on.screen.keyboard.key = LV_KEY_ENTER;
    EXPECT_EQ(on.page.times_back, 1);
}

TEST(back_key_may_delete_its_page)
{
    OnPager on;
    on.page.goes_when_asked = true;
    press_key(LV_KEY_BACKSPACE);
    EXPECT_EQ(on.page.times_back, 1);
    EXPECT_TRUE(on.page.root == nullptr);
}

TEST(back_key_goes_nowhere_when_its_page_is_deleted_before_the_click)
{
    OnPager on;
    lv_group_send_data(on.screen.group, LV_KEY_ESC);
    lv_obj_delete(on.page.root);
    on.page.root = nullptr;
    on.screen.run(50);
    EXPECT_EQ(on.page.times_back, 0);
}

/* Made after the page, with a parent that was not there yet either. */
TEST(back_key_reaches_the_page_from_every_widget_on_it)
{
    OnPager on;
    lv_obj_t *const box = lv_obj_create(on.page.root);
    on.focus(lv_button_create(box));
    press_key(LV_KEY_BACKSPACE);
    EXPECT_EQ(on.page.times_back, 1);
}

TEST(backspace_deletes_a_letter_only_while_it_is_not_the_way_back)
{
    OnPager on;
    lv_obj_t *const field = lv_textarea_create(on.page.root);
    lv_textarea_set_text(field, "ab");
    on.focus(field);
    set_backspace_back(false);
    press_key(LV_KEY_BACKSPACE);
    EXPECT_EQ(letters_of(field), "a");
    EXPECT_EQ(on.page.times_back, 0);
    set_backspace_back(true);
    press_key(LV_KEY_BACKSPACE);
    EXPECT_EQ(letters_of(field), "a");
    EXPECT_EQ(on.page.times_back, 1);
}

/* Two pages had it; with the first gone it still goes back, with the second a letter goes. */
TEST(backspace_deletes_a_letter_again_after_the_last_page)
{
    const OnBoard pager(Board::Pager);
    lv_obj_t *const field = lv_textarea_create(lv_screen_active());
    const auto left_of_ab = [field] {
        lv_group_add_obj(ScriptedScreen::get().group, field);
        lv_group_focus_obj(field);
        lv_textarea_set_text(field, "ab");
        press_key(LV_KEY_BACKSPACE);
        return letters_of(field);
    };
    {
        SwipedPage below;
        { SwipedPage above; }
        EXPECT_EQ(left_of_ab(), "ab");
    }
    EXPECT_EQ(left_of_ab(), "a");
    empty(ScriptedScreen::get().group);
    lv_obj_delete(field);
}

/* What lies on the top layer has no page of its own. */
TEST(back_key_on_the_top_layer_goes_back_on_the_page_below)
{
    lv_obj_t *over = lv_button_create(lv_layer_top());
    {
        OnPager on;
        on.focus(over);
        press_key(LV_KEY_BACKSPACE);
        EXPECT_EQ(on.page.times_back, 1);
    }
    lv_group_add_obj(ScriptedScreen::get().group, over);
    lv_group_focus_obj(over);
    press_key(LV_KEY_BACKSPACE);            /* the page is gone, and hears nothing */
    lv_obj_delete(over);
}

TEST(back_key_goes_to_the_page_that_covers_the_other)
{
    const OnBoard pager(Board::Pager);
    AppPage app;
    int times_back = 0;
    count(back_button_of(app.page()), LV_EVENT_CLICKED, times_back);
    lv_obj_t *const above = ui_push_page(app.button, "Above");
    lv_group_focus_obj(lv_button_create(above));
    app.screen.run(SLIDE_MS);
    press_key(LV_KEY_BACKSPACE);
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
    EXPECT_EQ(times_back, 0);
    lv_group_add_obj(app.screen.group, app.button);         /* the page above took the keys from it */
    lv_group_focus_obj(app.button);
    press_key(LV_KEY_BACKSPACE);
    EXPECT_EQ(times_back, 1);
}

/* Both pages listen there. */
TEST(back_key_on_the_top_layer_goes_back_on_the_page_that_covers_the_other)
{
    const OnBoard pager(Board::Pager);
    AppPage app;
    lv_obj_t *const above = ui_push_page(app.button, "Above");
    app.screen.run(SLIDE_MS);
    int above_back = 0, below_back = 0;
    count(back_button_of(app.page()), LV_EVENT_CLICKED, below_back);
    count(ui_page_back_button(ui_page_of(above)), LV_EVENT_CLICKED, above_back);
    lv_obj_t *const over = lv_button_create(lv_layer_top());
    lv_group_add_obj(app.screen.group, over);
    lv_group_focus_obj(over);
    press_key(LV_KEY_BACKSPACE);
    EXPECT_EQ(above_back, 1);
    EXPECT_EQ(below_back, 0);
    lv_obj_delete(over);
    app.screen.run(SLIDE_MS);
}

TEST(back_key_on_a_message_clicks_its_last_button)
{
    const OnBoard pager(Board::Pager);
    AppPage app;
    for (const bool goes_back : { true, false }) {
        set_backspace_back(goes_back);
        const char *const words[] = { "Delete", "Cancel" };
        lv_obj_t *const box = ui_show_message("Question", "Delete it?", words, 2);
        KeyHolder::end_held_press();
        int cancels = 0;
        count(ui_message_button(box, 1), LV_EVENT_CLICKED, cancels);
        lv_group_focus_obj(ui_message_button(box, 0));
        press_key(LV_KEY_BACKSPACE);
        press_key(LV_KEY_ESC);
        EXPECT_EQ(cancels, goes_back ? 2 : 0);
        lv_msgbox_close(box);
        app.screen.run(500);
    }
}

TEST(watch_has_no_back_key)
{
    SwipedPage page;
    lv_group_add_obj(page.screen.group, page.button);
    lv_group_focus_obj(page.button);
    press_key(LV_KEY_BACKSPACE);
    press_key(LV_KEY_ESC);
    EXPECT_EQ(page.times_back, 0);
}
#endif /* LVGL_HOST_TEST */
