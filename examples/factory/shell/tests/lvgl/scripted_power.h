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
    bool has_usb() const override { return has_usb_; }
    bool can_shut_down() const override { return kind_ != PowerOffKind::ShipMode || !has_usb_; }
    bool shut_down() override
    {
        story += " off";
        on_top = texts_in(lv_layer_top());
        return goes_off;
    }
    void sleep() override
    {
        story += " sleep";
        on_top = texts_in(lv_layer_top());
    }
    void restart() override
    {
        story += " restart";
        on_top = texts_in(lv_layer_top());
    }

    PowerOffKind kind_ = PowerOffKind::Shutdown;
    bool has_usb_ = false;
    bool goes_off = true;               /* as in the simulator, where the watch goes on after it */
    std::string story, on_top;          /* what was shown at the end */
};

inline ScriptedPower s_power;
inline std::function<void()> s_while_waiting;       /* what goes on during the last screen */

inline const lv_image_dsc_t &picture_of_test()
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
        screen.run(50);
    }
    void answer(const char *word)
    {
        lv_obj_t *const button = button_saying(lv_layer_top(), word);
        EXPECT_TRUE(button != nullptr);
        if (button) tap(button);
        screen.run(50);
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
