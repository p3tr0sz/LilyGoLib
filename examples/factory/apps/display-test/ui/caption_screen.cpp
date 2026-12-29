#include "caption.h"
#include "create_screen.h"
#include "services/display/display.h"
#include "test_picture.h"

namespace display_test {

namespace {

class CaptionScreen final : public AppScreen, public PowerListener, public ButtonHandler, private PictureControls {
public:
    explicit CaptionScreen(AppCloser &closer) : closer_(closer) {}

    void build(lv_obj_t *root) override
    {
        picture_.build(root);
        caption_.build(root);
        picture_.take_keys(lv_group_get_default());
        step(0);
    }
    void screen_off() override { caption_.screen_off(); }
    void screen_on() override { caption_.screen_on(); }
    bool handle_button(AppButton button, ButtonPress press) override { return press_button(*this, button, press); }

private:
    void tapped() override { step(1); }
    void held() override { step(-1); }
    void step(int steps) override
    {
        picture_.step(steps);
        picture_.write_name(caption_.name());
        caption_.show();
    }
    void show_or_hide_words() override
    {
        if (caption_.is_shown()) caption_.hide();
        else caption_.show();
    }
    void leave() override { closer_.close(); }

    AppCloser &closer_;
    const ScreenStaysOn while_it_is_looked_at_;
    TestPicture picture_{ *this };
    Caption caption_;
};

}   // namespace

AppInstance create_caption_screen(AppCloser &closer)
{
    auto screen = std::make_unique<CaptionScreen>(closer);
    AppInstance instance;
    instance.power = screen.get();
    instance.buttons = screen.get();
    instance.screen = std::move(screen);
    return instance;
}

}   // namespace display_test
