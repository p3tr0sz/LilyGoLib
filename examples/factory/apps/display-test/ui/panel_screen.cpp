#include "button_panel.h"
#include "create_screen.h"
#include "services/display/display.h"
#include "test_picture.h"

namespace display_test {

namespace {

class PanelScreen final : public AppScreen, public ButtonHandler, private PictureControls {
public:
    explicit PanelScreen(AppCloser &closer) : closer_(closer) {}

    void build(lv_obj_t *root) override
    {
        picture_.build(root);
        panel_.build(root);
        step(0);
        panel_.show();
    }
    bool handle_button(AppButton button, ButtonPress press) override { return press_button(*this, button, press); }

private:
    void tapped() override
    {
        if (panel_.is_shown()) step(1);
        else show_panel();
    }
    void held() override { show_or_hide_words(); }
    void step(int steps) override
    {
        picture_.step(steps);
        picture_.write_name(panel_.name());
    }
    void show_or_hide_words() override
    {
        if (panel_.is_shown()) hide_panel();
        else show_panel();
    }
    void leave() override { closer_.close(); }

    /* The keys go to the buttons, and to the picture while there are none. */
    void show_panel()
    {
        panel_.show();
        picture_.give_up_keys();
    }
    void hide_panel()
    {
        picture_.take_keys(lv_group_get_default());
        panel_.hide();
    }

    AppCloser &closer_;
    const ScreenStaysOn while_it_is_looked_at_;
    TestPicture picture_{ *this };
    ButtonPanel panel_{ *this };
};

}   // namespace

AppInstance create_panel_screen(AppCloser &closer)
{
    auto screen = std::make_unique<PanelScreen>(closer);
    AppInstance instance;
    instance.buttons = screen.get();
    instance.screen = std::move(screen);
    return instance;
}

}   // namespace display_test
