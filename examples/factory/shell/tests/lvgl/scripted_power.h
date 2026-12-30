/**
 * @file  scripted_power.h
 * @brief A watch that a test switches off: what its power chip answers, and everything that happened, in order.
 */
#pragma once

#include "ringing_watch.h"

#include "shell/leaving_watch.h"
#include "ui_kit/tests/lvgl/board_of_test.h"
#include "ui_kit/tests/lvgl/held_control.h"

class ScriptedPower final : public PowerSwitch {
public:
    PowerOffKind kind() const override { return kind_; }
    const char *chip_name() const override { return "Test PMIC"; }
    bool can_shut_down() const override { return kind_ != PowerOffKind::ShipMode || !is_usb_in; }
    bool shut_down() override
    {
        story += " off";
        note_screen();
        return goes_off;
    }
    void sleep() override
    {
        story += " sleep";
        note_screen();
    }
    void restart() override
    {
        story += " restart";
        note_screen();
    }

    PowerOffKind kind_ = PowerOffKind::Shutdown;
    bool is_usb_in = false;
    bool goes_off = true;               /* as in the simulator, where the watch goes on after it */
    std::string story, on_top;          /* what was shown at the end */
    const void *picture = nullptr;      /* then */

private:
    void note_screen()
    {
        on_top = texts_in(lv_layer_top());
        lv_obj_t *const image = find_widget(lv_layer_top(), &lv_image_class);
        picture = image ? lv_image_get_src(image) : nullptr;
    }
};

inline ScriptedPower s_power;
inline std::function<void()> s_while_waiting;       /* what goes on during the last screen */

/* Two different ones. */
template <int NUMBER = 0> const lv_image_dsc_t &picture_of_test()
{
    static uint8_t pixels[16 * 16 * 2];
    static lv_image_dsc_t image = {};
    image.header.magic = LV_IMAGE_HEADER_MAGIC;
    image.header.cf = LV_COLOR_FORMAT_RGB565;
    image.header.w = image.header.h = 16;
    image.header.stride = 16 * 2;
    image.data = pixels;
    image.data_size = sizeof(pixels);
    return image;
}

/* Longer than the question hears nothing at first (ui_kit/hasty_press.h). */
constexpr uint32_t QUESTION_IS_READ_MS = 600;

/* With the page of an app that has a button, and a finger, an encoder and keys. */
struct WatchToLeave : AppBelow {
    WatchToLeave()
    {
        s_power = ScriptedPower();
        s_while_waiting = [] {};
    }

    void leave(Leaving how)
    {
        leaving.leave(how);
        screen.run(QUESTION_IS_READ_MS);
    }
    /* Of the question. */
    static lv_obj_t *button_of(const char *word)
    {
        lv_obj_t *const label = find_text(lv_layer_top(), word);
        return label ? lv_obj_get_parent(label) : nullptr;
    }
    void answer(const char *word)
    {
        lv_obj_t *const pressed = button_of(word);
        EXPECT_TRUE(pressed != nullptr);
        if (pressed) tap(pressed);
        screen.run(QUESTION_IS_READ_MS);
    }
    static std::string shown() { return texts_in(lv_layer_top()); }
    static const std::string &story() { return s_power.story; }

    LeavingWatch leaving{ { s_power,
                            [] { s_power.story += " save"; },
                            [](uint32_t ms) {
                                s_power.story += " " + std::to_string(ms) + "ms";
                                s_while_waiting();
                            },
                            [](const char *title, const char *text) { s_power.story += std::string(" [") + title + "|" + text + "]"; },
                            LV_FONT_DEFAULT, picture_of_test() } };
};
