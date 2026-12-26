#if defined(LIFECYCLE_HOST_TEST)
#include "apps/qr-code/domain/qr_template.h"

#include "fake_watch.h"
#include "tools/host_test.h"

using namespace qr_code;

namespace {
const char *const WEBSITE = "https://www.lilygo.cc";
}

TEST(qr_templates_are_in_the_order_of_the_list)
{
    EXPECT_TRUE(template_in_row(0) == QrTemplate::Device);
    EXPECT_TRUE(template_in_row(1) == QrTemplate::WiFi);
    EXPECT_TRUE(template_in_row(2) == QrTemplate::Position);
    EXPECT_TRUE(template_in_row(3) == QrTemplate::Custom);
}

TEST(qr_templates_without_gnss_leave_the_position_out)
{
    EXPECT_TRUE(template_in_row_without_gnss(0) == QrTemplate::Device);
    EXPECT_TRUE(template_in_row_without_gnss(1) == QrTemplate::WiFi);
    EXPECT_TRUE(template_in_row_without_gnss(2) == QrTemplate::Custom);
}

TEST(qr_template_of_a_row_that_does_not_exist_is_the_device)
{
    EXPECT_TRUE(template_in_row(4) == QrTemplate::Device);
    EXPECT_TRUE(template_in_row(UINT32_MAX) == QrTemplate::Device);
    EXPECT_TRUE(template_in_row_without_gnss(3) == QrTemplate::Device);
}

TEST(qr_template_replaces_what_the_code_holds)
{
    FakeWatch watch;
    const QrText typed("typed");
    EXPECT_EQ(shown(template_text(QrTemplate::Device, watch, typed)), shown(device_text(watch)));
    EXPECT_EQ(shown(template_text(QrTemplate::WiFi, watch, typed)), shown(wifi_text(watch)));
    EXPECT_EQ(shown(template_text(QrTemplate::Position, watch, typed)), shown(position_text(watch)));
}

TEST(qr_template_custom_keeps_what_the_code_holds)
{
    EXPECT_EQ(shown(template_text(QrTemplate::Custom, FakeWatch(), QrText("typed"))), "typed");
}

TEST(qr_template_custom_starts_with_a_web_address)
{
    EXPECT_EQ(shown(template_text(QrTemplate::Custom, FakeWatch(), QrText())), WEBSITE);
}

TEST(qr_template_asks_for_the_position_only_when_it_shows_it)
{
    FakeWatch watch;
    template_text(QrTemplate::Device, watch, QrText());
    template_text(QrTemplate::WiFi, watch, QrText());
    template_text(QrTemplate::Custom, watch, QrText());
    EXPECT_EQ(watch.position_questions, 0);
    template_text(QrTemplate::Position, watch, QrText());
    EXPECT_EQ(watch.position_questions, 1);
}
#endif
