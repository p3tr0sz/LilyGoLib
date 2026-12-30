#include "screens.h"

#include "leave_on_hold.h"
#include "power_words.h"
#include "ui_kit/cards.h"
#include "ui_kit/labels.h"
#include "ui_kit/made.h"
#include "ui_kit/theme.h"
#include "usb_watch.h"

namespace power {

namespace {

class WatchScreen final : public AppScreen {
public:
    WatchScreen(const PowerSwitch &power, WatchLeaver &leaver) : power_(power), leaver_(leaver) {}

    void build(lv_obj_t *root) override;
    PowerListener &power() { return usb_watch_; }

private:
    void add_row(lv_obj_t *root, const char *symbol, lv_color_t color, const char *title, Leaving how);
    void show(bool can_shut_down);

    const PowerSwitch &power_;
    WatchLeaver &leaver_;
    lv_obj_t *ship_mode_line_ = nullptr;        /* only where there is ship mode */
    UsbWatch usb_watch_{ power_, [this](bool can_shut_down) { show(can_shut_down); } };
};

void WatchScreen::build(lv_obj_t *root)
{
    const PowerOffKind kind = power_.kind();
    if (kind == PowerOffKind::ShipMode) ship_mode_line_ = ui_made(ui_create_note(root, ""));
    add_row(root, LV_SYMBOL_POWER, UI_COLOR_POWER_OFF, power_off_row(kind), Leaving::PowerOff);
    if (offers_sleep(kind)) add_row(root, LV_SYMBOL_PAUSE, UI_COLOR_SLEEP, "Sleep", Leaving::Sleep);
    add_row(root, LV_SYMBOL_REFRESH, UI_COLOR_RESTART, "Restart", Leaving::Restart);
    lv_obj_set_style_text_align(ui_made(ui_create_note(root, HOLD_LINE)), LV_TEXT_ALIGN_CENTER, 0);
    usb_watch_.start();
}

void WatchScreen::add_row(lv_obj_t *root, const char *symbol, lv_color_t color, const char *title, Leaving how)
{
    leave_on_hold_as_the_page_says(ui_made(ui_create_action_row(root, symbol, color, title)), how, leaver_);
}

void WatchScreen::show(bool can_shut_down)
{
    if (!ship_mode_line_) return;
    ui_label_set_text_if_changed(ship_mode_line_, ship_mode_line(can_shut_down));
    lv_obj_set_style_text_color(ship_mode_line_, can_shut_down ? UI_COLOR_TEXT_SECONDARY : UI_COLOR_WARNING, 0);
}

}   // namespace

AppInstance create_watch_screen(const PowerSwitch &power, WatchLeaver &leaver)
{
    auto screen = std::make_unique<WatchScreen>(power, leaver);
    AppInstance instance;
    instance.power = &screen->power();
    instance.screen = std::move(screen);
    return instance;
}

}   // namespace power
