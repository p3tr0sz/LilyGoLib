#include "screens.h"

#include "action_button.h"
#include "leave_on_hold.h"
#include "overview_card.h"
#include "power_words.h"
#include "ui_kit/labels.h"
#include "ui_kit/theme.h"
#include "usb_watch.h"

namespace power {

namespace {

class BoardScreen final : public AppScreen {
public:
    BoardScreen(const PowerSwitch &power, WatchLeaver &leaver) : power_(power), leaver_(leaver), overview_(power.kind()) {}

    void build(lv_obj_t *root) override;
    PowerListener &power() { return usb_watch_; }

private:
    void add_power_off(lv_obj_t *root);
    void add_others(lv_obj_t *root);
    void show(bool can_shut_down);

    const PowerSwitch &power_;
    WatchLeaver &leaver_;
    OverviewCard overview_;
    lv_obj_t *power_off_detail_ = nullptr;
    UsbWatch usb_watch_{ power_, [this](bool can_shut_down) { show(can_shut_down); } };
};

void BoardScreen::build(lv_obj_t *root)
{
    overview_.build(root, power_.chip_name());
    add_power_off(root);
    add_others(root);
    usb_watch_.start();
}

void BoardScreen::add_power_off(lv_obj_t *root)
{
    const PowerOffKind kind = power_.kind();
    const ActionButton main = create_main_button(root, { LV_SYMBOL_POWER, explanation(kind).title, "" }, color_of(kind));
    leave_on_hold(main.button, Leaving::PowerOff, power_off_hint(kind), leaver_);
    power_off_detail_ = main.detail;
}

void BoardScreen::add_others(lv_obj_t *root)
{
    const PowerOffKind kind = power_.kind();
    if (offers_sleep(kind)) {
        const ActionTexts texts = { LV_SYMBOL_PAUSE, "Sleep", sleep_detail(kind) };
        leave_on_hold(create_other_button(root, texts, lv_color_hex(0x2B7DE9)).button, Leaving::Sleep, SLEEP_HINT, leaver_);
    }
    const ActionTexts texts = { LV_SYMBOL_REFRESH, "Restart", RESTART_DETAIL };
    leave_on_hold(create_other_button(root, texts, UI_COLOR_ACCENT).button, Leaving::Restart, RESTART_HINT, leaver_);
}

void BoardScreen::show(bool can_shut_down)
{
    overview_.show(can_shut_down);
    ui_label_set_text_if_changed(power_off_detail_, power_off_detail(power_.kind(), can_shut_down));
}

}   // namespace

AppInstance create_board_screen(const PowerSwitch &power, WatchLeaver &leaver)
{
    auto screen = std::make_unique<BoardScreen>(power, leaver);
    AppInstance instance;
    instance.power = &screen->power();
    instance.screen = std::move(screen);
    return instance;
}

}   // namespace power
