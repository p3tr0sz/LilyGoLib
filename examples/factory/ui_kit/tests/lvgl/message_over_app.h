/**
 * @file  message_over_app.h
 * @brief A question over the page of an app, and the ways a person has to answer it.
 */
#pragma once

#include "app_on_page.h"
#include "app_page.h"
#include "ui_kit/key_holder.h"
#include "ui_kit/message_box.h"
#include "ui_kit/message_view.h"

#include <string>

inline uint32_t messages_open() { return lv_obj_get_child_count(lv_layer_top()); }
/* What an encoder or a key would press. */
inline lv_obj_t *focused_by_keys() { return lv_group_get_focused(KeyHolder::group_with_keys()); }
inline std::string word_on(lv_obj_t *button) { return lv_label_get_text(find_widget(button, &lv_label_class)); }

/* The toasts of the test before are gone, and the encoder is with the app, as the shell has it. */
struct AppBelow : AppPage {
    AppBelow()
    {
        screen.run(3000);
        lv_group_focus_obj(button);
        screen.run(50);
    }

    void tap(lv_obj_t *widget)
    {
        lv_area_t area;
        lv_obj_get_coords(widget, &area);
        screen.press(screen.finger, (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2);
        screen.lift(screen.finger);
    }
    void press_enter()
    {
        screen.press(screen.encoder);
        screen.lift(screen.encoder);
    }
    bool is_the_encoder_here() { return KeyHolder::group_with_keys() == screen.group
                                        && lv_indev_get_group(screen.encoder.device) == screen.group
                                        && lv_indev_get_group(screen.keyboard.device) == screen.group; }
};

/* " 0" for each answer. */
struct Question {
    std::string heard;
    MessageBox box{ [this](size_t button) { heard += " " + std::to_string(button); } };

    bool ask() { return box.open("Question", "Delete this file?", { "Delete", "Rename", "Cancel" }); }
    bool tell() { return box.open("Offline", "Connect to Wi-Fi first", { "OK" }); }
};

/* On the message opened last. */
inline lv_obj_t *button_with(const char *word)
{
    return lv_obj_get_parent(find_text(lv_obj_get_child(lv_layer_top(), -1), word));
}
