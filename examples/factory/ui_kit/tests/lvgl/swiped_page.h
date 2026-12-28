/**
 * @file  swiped_page.h
 * @brief A page that goes back with a finger or a key, for the tests of both, and what comes of it.
 */
#pragma once

#include "board_of_test.h"
#include "scripted_screen.h"
#include "ui_kit/feedback.h"
#include "ui_kit/page.h"

/* `times` goes on from what it is, and has to live as long as the widget. */
inline void count(lv_obj_t *widget, lv_event_code_t event, int &times)
{
    lv_obj_add_event_cb(widget, [](lv_event_t *heard) { ++*static_cast<int *>(lv_event_get_user_data(heard)); }, event, &times);
}

/* Full size on the screen, with a button in the middle. It stays when it is asked to go back, unless goes_when_asked. */
class SwipedPage {
public:
    explicit SwipedPage(lv_obj_t *parent = lv_screen_active())
    {
        s_felt = 0;
        ui_set_feedback([](Feedback kind) { s_felt += kind == Feedback::Tap ? 1 : 100; });
        root = full_size(parent);
        back = lv_button_create(root);
        lv_obj_add_event_cb(back, [](lv_event_t *event) { static_cast<SwipedPage *>(lv_event_get_user_data(event))->asked(event); },
                            LV_EVENT_CLICKED, this);
        button = lv_button_create(root);
        lv_obj_set_size(button, LV_PCT(50), LV_PCT(50));
        lv_obj_center(button);
        count(button, LV_EVENT_CLICKED, taps);
        ui_enable_page_back(root, back);
        screen.run(50);
    }
    ~SwipedPage()
    {
        screen.finger.down = screen.keyboard.down = false;
        if (root) lv_obj_delete(root);
        screen.run(400);
        ui_set_feedback(nullptr);
    }
    SwipedPage(const SwipedPage &) = delete;
    SwipedPage &operator=(const SwipedPage &) = delete;

    static lv_obj_t *full_size(lv_obj_t *parent)
    {
        lv_obj_t *const box = lv_obj_create(parent);
        lv_obj_remove_style_all(box);
        lv_obj_set_size(box, LV_PCT(100), LV_PCT(100));
        return box;
    }

    static int32_t width() { return lv_display_get_horizontal_resolution(nullptr); }
    static int32_t height() { return lv_display_get_vertical_resolution(nullptr); }

    void swipe(int32_t from_x, int32_t dx, int32_t dy = 0, uint32_t ms = 200)
    {
        screen.press(screen.finger, from_x, height() / 2);
        screen.slide(screen.finger, dx, dy, ms);
        screen.lift(screen.finger);
        screen.run(300);
    }

    int32_t x() const { return lv_obj_get_style_x(root, LV_PART_MAIN); }
    static int felt() { return s_felt; }

    ScriptedScreen &screen = ScriptedScreen::get();
    lv_obj_t *root, *back, *button;
    int times_back = 0, taps = 0;
    bool goes_when_asked = false;
    lv_indev_t *asked_by = nullptr;         /* what the back button heard the last click from */

private:
    void asked(lv_event_t *event)
    {
        times_back++;
        asked_by = static_cast<lv_indev_t *>(lv_event_get_param(event));
        if (!goes_when_asked) return;
        lv_obj_delete(root);
        root = nullptr;
    }
    static inline int s_felt = 0;
};

/* The page with a finger on it that came down at from_x and has gone so far since. */
struct Swiping : SwipedPage {
    explicit Swiping(int32_t dx, int32_t dy = 0, int32_t from_x = 100)
    {
        screen.press(screen.finger, from_x, height() / 2);
        move(dx, dy);
    }
    void move(int32_t dx, int32_t dy = 0)
    {
        screen.slide(screen.finger, dx, dy, 100);
        screen.run(40);         /* the finger is read, and then looked at */
    }
    void let_go(uint32_t ms = 300)
    {
        screen.finger.down = false;
        screen.run(ms);
    }
};
