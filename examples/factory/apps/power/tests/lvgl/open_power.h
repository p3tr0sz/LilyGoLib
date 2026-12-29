/**
 * @file  open_power.h
 * @brief The Power app opened on the page of each kind of board, over a power chip that the test scripts. What it asks for is
 *        only written down: what comes then is for shell/tests/lvgl/leaving_watch_test.cpp.
 */
#pragma once

#include "apps/power/ui/screens.h"
#include "ui_kit/feedback.h"
#include "ui_kit/tests/lvgl/app_on_page.h"
#include "ui_kit/tests/lvgl/board_of_test.h"

#include <string>

namespace power {

class FakePower final : public PowerSwitch {
public:
    explicit FakePower(PowerOffKind kind) : kind_(kind) {}

    PowerOffKind kind() const override { return kind_; }
    const char *chip_name() const override { return "AXP2101"; }
    bool can_shut_down() const override
    {
        looks++;
        return !is_usb_in;
    }
    bool shut_down() override { return true; }
    void sleep() override {}
    void restart() override {}

    bool is_usb_in = false;
    mutable int looks = 0;

private:
    const PowerOffKind kind_;
};

/* " off", " restart" and " sleep". */
class WrittenLeaver final : public WatchLeaver {
public:
    void leave(Leaving how) override
    {
        asked += how == Leaving::PowerOff ? " off" : how == Leaving::Restart ? " restart" : " sleep";
    }
    std::string asked;
};

/* A page of the watch or of a small board, whichever the test runs on. */
class OpenPower : public AppOnPage {
public:
    static constexpr uint32_t HOLD_MS = 1000;

    explicit OpenPower(Board board = Board::Ultra, PowerOffKind kind = PowerOffKind::Shutdown) : board_(board), chip(kind)
    {
        const bool is_watch = board == Board::Ultra;
        AppInstance instance = is_watch ? create_watch_screen(chip, leaver) : create_board_screen(chip, leaver);
        power = instance.power;
        open(std::move(instance.screen));
    }
    ~OpenPower()
    {
        lift();
        close();
        run(3000);                      /* a toast goes before the next test */
    }

    /* The row or the button with this title. */
    lv_obj_t *control(const char *title)
    {
        lv_obj_t *widget = find_text(page(), title);
        while (widget && !lv_obj_has_flag(widget, LV_OBJ_FLAG_CLICKABLE)) widget = lv_obj_get_parent(widget);
        return widget;
    }
    void put_finger_on(const char *title)
    {
        lv_obj_t *const widget = control(title);
        lv_obj_scroll_to_view(widget, LV_ANIM_OFF);
        lv_obj_update_layout(widget);
        lv_area_t area;
        lv_obj_get_coords(widget, &area);
        screen().press(screen().finger, (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2);
    }
    void lift()
    {
        screen().lift(screen().finger);
        run(50);
    }
    void tap(const char *title)
    {
        put_finger_on(title);
        run(50);
        lift();
    }
    void hold(const char *title)
    {
        put_finger_on(title);
        run(HOLD_MS);
        lift();
    }
    bool says(const char *text) { return find_text(page(), text) != nullptr; }
    static bool is_toast(const char *text) { return find_text(lv_layer_top(), text) || find_text(lv_layer_sys(), text); }

    static ScriptedScreen &screen() { return ScriptedScreen::get(); }

private:
    const OnBoard board_;               /* first: what is made after it is on that board */

public:
    FakePower chip;
    WrittenLeaver leaver;
    PowerListener *power = nullptr;
};

}   // namespace power
