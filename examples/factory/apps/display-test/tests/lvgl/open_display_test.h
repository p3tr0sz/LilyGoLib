/**
 * @file  open_display_test.h
 * @brief A screen of the app on the shell's page for a whole screen, worked by finger, encoder, keys and buttons.
 */
#pragma once

#include "apps/display-test/ui/create_screen.h"
#include "ui_kit/tests/lvgl/app_on_page.h"
#include "ui_kit/tests/lvgl/back_button.h"
#include "ui_kit/tests/lvgl/board_of_test.h"

#include <string>

namespace display_test {

class OpenScreen {
public:
    explicit OpenScreen(AppInstance (*create)(AppCloser &))
    {
        lv_group_set_default(screen.group);
        s_times_back = 0;
        content = ui_create_bare_page(lv_screen_active(), [](lv_event_t *) { s_times_back++; });
        app = create(closer);
        app.screen->build(content);
        run(50);
    }
    ~OpenScreen() { close(); }
    OpenScreen(const OpenScreen &) = delete;
    OpenScreen &operator=(const OpenScreen &) = delete;

    /* In the order of the shell. */
    void close()
    {
        if (!app.screen) return;
        ui_release_app_page(content);
        app.screen.reset();
        ui_destroy_app_page(content);
        run(500);
    }

    void run(uint32_t ms) { screen.run(ms); }
    void tap(int32_t x, int32_t y) { touch(x, y, 60); }
    void hold(int32_t x, int32_t y) { touch(x, y, 600); }
    void swipe(int32_t x, int32_t y, int32_t dx, int32_t dy)
    {
        screen.press(screen.finger, x, y);
        screen.slide(screen.finger, dx, dy, 200);
        screen.lift(screen.finger);
        run(500);                               /* a page that follows the finger slides out */
    }
    void press_key(uint32_t key, uint32_t ms = 60)
    {
        screen.keyboard.key = key;
        screen.press(screen.keyboard);
        run(ms);
        screen.lift(screen.keyboard);
    }
    void turn(int steps)
    {
        screen.encoder.turned = static_cast<int16_t>(steps);
        run(40);
    }
    void press_encoder(uint32_t ms = 60)
    {
        screen.press(screen.encoder);
        run(ms);
        screen.lift(screen.encoder);
    }
    bool press_button(ButtonPress press) { return app.buttons->handle_button(AppButton::Boot, press); }

    /* "03/13  Red", or nothing while the words are hidden. */
    std::string words() const { return words_on(content); }

    static int times_back() { return s_times_back; }

    struct Closer final : AppCloser {
        void close() override { times_asked++; }
        int times_asked = 0;
    } closer;
    ScriptedScreen &screen = ScriptedScreen::get();
    AppInstance app;
    lv_obj_t *content = nullptr;

private:
    void touch(int32_t x, int32_t y, uint32_t ms)
    {
        screen.press(screen.finger, x, y);
        run(ms);
        screen.lift(screen.finger);
    }
    static std::string words_on(lv_obj_t *object)
    {
        if (lv_obj_has_flag(object, LV_OBJ_FLAG_HIDDEN)) return "";
        if (lv_obj_check_type(object, &lv_label_class) && whole_text(object).find("/13  ") != std::string::npos) return whole_text(object);
        std::string words;
        for (uint32_t i = 0; i < lv_obj_get_child_count(object); i++) {
            words += words_on(lv_obj_get_child(object, static_cast<int32_t>(i)));
        }
        return words;
    }

    static inline int s_times_back = 0;
};

/* On the watch, held upright. */
struct OpenCaption : OpenScreen {
    OpenCaption() : OpenScreen(create_caption_screen) {}
};

template <Board BOARD> struct OpenPanel : private MadeFor<BOARD>, public OpenScreen {
    OpenPanel() : OpenScreen(create_panel_screen) {}
};

}   // namespace display_test
