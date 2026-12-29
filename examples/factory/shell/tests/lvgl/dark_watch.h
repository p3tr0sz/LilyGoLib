/**
 * @file  dark_watch.h
 * @brief A watch with real LVGL whose display goes dark, and an app that is told of it.
 */
#pragma once

#include "ringing_watch.h"

#include "shell/dark_screen.h"

constexpr uint8_t LIT_LEVEL = 180;

/* The backlight, and what a person would have seen the moment it came on. */
struct FakeBacklight {
    std::string told;
    int level = LIT_LEVEL;
    int frames_drawn_late = 0;
    bool was_covered = false;
    std::string app_said, on_top;
};
inline FakeBacklight s_backlight;

struct LampScript {
    std::function<void(AppCloser &)> on_dark = [](AppCloser &) {}, on_lit = [](AppCloser &) {};
};
inline LampScript s_lamp;
inline lv_obj_t *s_lamp_label = nullptr;
inline int s_lamp_taps = 0;

/* A button over the whole page that says whether the display is lit, and how often one of the board was pressed. A long press
 * closes it. */
class LampApp final : public AppScreen, public PowerListener, public ButtonHandler {
public:
    explicit LampApp(AppCloser &closer) : closer_(closer) {}
    ~LampApp() override { s_lamp_label = nullptr; }

    void build(lv_obj_t *content) override
    {
        lv_obj_t *button = lv_button_create(content);
        lv_obj_set_size(button, LV_PCT(100), LV_PCT(100));
        lv_obj_add_event_cb(button, [](lv_event_t *) { s_lamp_taps++; }, LV_EVENT_CLICKED, nullptr);
        s_lamp_label = lv_label_create(button);
        lv_label_set_text(s_lamp_label, "lit");
    }
    void screen_off() override
    {
        lv_label_set_text(s_lamp_label, "dark");
        s_lamp.on_dark(closer_);
    }
    void screen_on() override
    {
        lv_label_set_text(s_lamp_label, "lit again");
        s_lamp.on_lit(closer_);
    }
    bool handle_button(AppButton, ButtonPress press) override
    {
        lv_label_set_text_fmt(s_lamp_label, "pressed %d", ++presses_);
        if (press == ButtonPress::LongPress) closer_.close();
        return true;
    }

private:
    AppCloser &closer_;
    int presses_ = 0;
};

inline int &frames()
{
    static int count = 0;
    return count;
}

/* Something of the topmost layer that a finger would meet. */
inline bool is_covered()
{
    for (uint32_t i = 0; i < lv_obj_get_child_count(lv_layer_sys()); i++) {
        if (!lv_obj_has_flag(lv_obj_get_child(lv_layer_sys(), static_cast<int32_t>(i)), LV_OBJ_FLAG_HIDDEN)) return true;
    }
    return false;
}

struct DarkWatch : RingingWatch {
    DarkWatch()
    {
        s_backlight = FakeBacklight{};
        s_lamp = LampScript{};
        s_lamp_taps = 0;
        s_told.on_wake = [this] { display.light_now(); };
        stage.is_display_dark = [this] { return display.is_dark(); };
        lv_display_set_flush_cb(lv_display_get_default(), [](lv_display_t *d, const lv_area_t *, uint8_t *) {
            frames()++;
            lv_display_flush_ready(d);
        });
        app.create = [](const AppContext &context) {
            AppInstance instance;
            auto screen = std::make_unique<LampApp>(context.closer);
            instance.power = screen.get();
            instance.buttons = screen.get();
            instance.screen = std::move(screen);
            return instance;
        };
        ui_set_default_group(stage.launcher_group);         /* the encoder is on the icon */
        stage.screen.run(50);
    }

    void open_app()
    {
        host.open(app);
        stage.screen.run(50);
    }
    void go_dark()
    {
        display.go_dark(DarkScreen::signs(), LIT_LEVEL);
        s_backlight.told.clear();
        stage.screen.run(50);
    }
    /* As the shell looks every 200 ms. */
    void poll() { display.light_when_wanted(DarkScreen::signs()); }

    /* Down and up again before the shell looks. */
    void tap_shortly(lv_point_t place)
    {
        stage.screen.press(stage.screen.finger, place.x, place.y);
        stage.screen.lift(stage.screen.finger);
    }
    void press_key(ScriptedInput &input)
    {
        stage.screen.press(input);
        stage.screen.lift(input);
    }

    static void light(const char *how, uint8_t level)
    {
        s_backlight.told += how;
        s_backlight.level = level;
        s_backlight.was_covered = is_covered();
        s_backlight.app_said = s_lamp_label ? lv_label_get_text(s_lamp_label) : "";
        s_backlight.on_top = texts_in(lv_layer_top());
        const int before = frames();
        lv_refr_now(nullptr);
        s_backlight.frames_drawn_late = frames() - before;
    }



    FakeHeap heap;
    AppHost host{ stage, heap, NO_APPS, read_fake_ms };
    AppDescription app = fixture_app("lamp");
    DarkScreen dark_screen{ host, { [] { s_backlight.level = 0; }, [](uint8_t level) { light("fade in", level); },
                                    [](uint8_t level) { light("set level", level); } } };
    DarkDisplay display{ dark_screen };
};
