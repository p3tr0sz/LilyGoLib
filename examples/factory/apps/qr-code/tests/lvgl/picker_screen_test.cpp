#if defined(LVGL_HOST_TEST)
/**
 * @file  picker_screen_test.cpp
 * @brief The screen of the watch on real LVGL: the text under the code for every row, also with GNSS,
 *        which the simulator does not have.
 */
#include "open_screen.h"

#include "apps/qr-code/ui/code_card.h"
#include "services/display/display.h"
#include "tools/host_test.h"

using namespace qr_code;

namespace {

const char *const DEVICE_TEXT = "Device:Watch\nMAC:00:00:00:00:00:00";
const char *const WEBSITE = "https://www.lilygo.cc";

FakeWatch watch_without_gnss()
{
    FakeWatch watch;
    watch.is_gnss_built_in = false;
    return watch;
}

class OpenPicker : public OpenScreen {
public:
    explicit OpenPicker(const FakeWatch &with = FakeWatch()) : OpenScreen(create_picker_screen, with) {}
};

}   // namespace

TEST(qr_picker_says_what_the_code_of_every_row_holds)
{
    OpenPicker picker;
    picker.watch.stand_at(1, 2);
    EXPECT_EQ(picker.status(), DEVICE_TEXT);
    picker.pick(WIFI);
    EXPECT_EQ(picker.status(), "WiFi is not connected");
    picker.pick(POSITION);
    EXPECT_EQ(picker.status(), "geo:1.000000,2.000000");
    picker.pick(CUSTOM);
    EXPECT_EQ(picker.status(), WEBSITE);
    picker.pick(DEVICE);
    EXPECT_EQ(picker.status(), DEVICE_TEXT);
}

TEST(qr_picker_without_gnss_has_the_website_in_the_third_row)
{
    OpenPicker picker(watch_without_gnss());
    EXPECT_STREQ(lv_dropdown_get_options(picker.templates()), "Device\nWiFi\nWebsite");
    picker.pick(2);
    EXPECT_EQ(picker.status(), WEBSITE);
}

TEST(qr_picker_closes_properly)
{
    EXPECT_TRUE(closes_properly<OpenPicker>([](OpenPicker &) {}));
    EXPECT_TRUE(closes_properly<OpenPicker>([](OpenPicker &picker) { picker.pick(WIFI); }));
}

TEST(qr_picker_keeps_the_display_lit_until_it_is_closed)
{
    {
        const OpenPicker picker;
        EXPECT_FALSE(display_may_go_dark());
    }
    EXPECT_TRUE(display_may_go_dark());
}

TEST(qr_picker_gives_the_display_back_when_it_was_never_built)
{
    const FakeWatch watch;
    create_picker_screen(watch).reset();
    EXPECT_TRUE(display_may_go_dark());
}

TEST(qr_code_card_says_when_a_text_is_too_long)
{
    ScriptedScreen::get();
    lv_obj_t *page = lv_obj_create(lv_screen_active());
    CodeCard card;
    card.build(page, 128);
    EXPECT_TRUE(card.show_code("short"));
    EXPECT_FALSE(card.show_code(std::string(3000, 'a').c_str()));
    lv_obj_delete(page);
}
#endif
