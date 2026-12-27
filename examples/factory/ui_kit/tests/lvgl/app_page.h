/**
 * @file  app_page.h
 * @brief The page of an open app with two buttons on it, for the tests of what opens over it. Goes in the order of the
 *        shell.
 */
#pragma once

#include "lvgl_memory.h"
#include "plain_page.h"
#include "scripted_screen.h"

#include <functional>

class AppPage {
public:
    AppPage()
    {
        lv_group_set_default(screen.group);
        content = ui_create_app_page(lv_screen_active(), "App", [](lv_event_t *) {});
        button = lv_button_create(content);
        other_button = lv_button_create(content);
        screen.run(50);
    }
    ~AppPage() { close([] {}); }

    /* destroy_app: what the shell does between letting go of the page and deleting it. */
    void close(const std::function<void()> &destroy_app)
    {
        if (!content) return;
        ui_release_app_page(content);
        destroy_app();
        ui_destroy_app_page(content);
        content = nullptr;
        screen.run(500);
    }

    lv_obj_t *page() { return static_cast<lv_obj_t *>(lv_obj_get_user_data(content)); }
    /* Those that lie directly over this one: its other children are the bar and the content. */
    uint32_t pages_over() { return lv_obj_get_child_count(page()) - 2; }

    ScriptedScreen &screen = ScriptedScreen::get();
    lv_obj_t *content, *button, *other_button;
};

/* As the back key and an accepted back swipe do, on the page made last. */
inline void go_back() { lv_obj_send_event(s_back_button, LV_EVENT_CLICKED, nullptr); }

/* Longer than any page needs to slide in or out. */
constexpr uint32_t SLIDE_MS = 300;
