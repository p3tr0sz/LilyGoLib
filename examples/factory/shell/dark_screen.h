/**
 * @file  dark_screen.h
 * @brief What going dark means for LVGL and the open app; the backlight itself is the board's.
 */
#pragma once

#include "dark_cover.h"
#include "dark_display.h"

class AppHost;

struct Backlight {
    void (*fade_out)();                 /* as DarkStage has them */
    void (*fade_in)(uint8_t level);
    void (*set_level)(uint8_t level);
};

class DarkScreen final : public DarkStage {
public:
    /* Once LVGL runs. std::bad_alloc */
    DarkScreen(AppHost &host, const Backlight &backlight) : host_(host), backlight_(backlight) {}

    void cover() override { cover_.show(); }
    void uncover() override { cover_.hide(); }
    void fade_out() override { backlight_.fade_out(); }
    void fade_in(uint8_t level) override { backlight_.fade_in(level); }
    void set_level(uint8_t level) override { backlight_.set_level(level); }
    void tell_app_dark() override;
    void tell_app_lit() override;
    void draw() override;
    void note_activity() override;

    /* Now, for the DarkDisplay that this is the stage of. */
    static DisplaySigns signs();

private:
    AppHost &host_;
    const Backlight backlight_;
    DarkCover cover_;
};
