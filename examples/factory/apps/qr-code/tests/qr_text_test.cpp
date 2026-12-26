#if defined(LIFECYCLE_HOST_TEST)
#include "apps/qr-code/domain/qr_text.h"

#include "fake_watch.h"
#include "tools/host_test.h"

#include <string>

using namespace qr_code;

namespace {

std::string letters(size_t count)
{
    return std::string(count, 'a');
}

std::string wifi_code_for(const char *network)
{
    FakeWatch watch;
    watch.connect_to(network, "10.0.0.2");
    return shown(wifi_text(watch));
}

std::string position_code_for(double latitude, double longitude)
{
    FakeWatch watch;
    watch.stand_at(latitude, longitude);
    return shown(position_text(watch));
}

}   // namespace

TEST(qr_text_starts_empty)
{
    const QrText text;
    EXPECT_TRUE(text.is_empty());
    EXPECT_EQ(text.length(), 0u);
    EXPECT_EQ(shown(text), "");
}

TEST(qr_text_adding_nothing_changes_nothing)
{
    QrText text("a");
    text.append(nullptr);
    text.append("");
    text.append_escaped(nullptr);
    text.append_escaped("");
    EXPECT_EQ(shown(text), "a");
    EXPECT_TRUE(QrText(nullptr).is_empty());
}

TEST(qr_text_holds_255_bytes)
{
    EXPECT_EQ(QrText::MAX_LENGTH, 255u);
    const std::string longest = letters(255);
    EXPECT_EQ(shown(QrText(longest.c_str())), longest);
}

TEST(qr_text_cuts_off_what_does_not_fit)
{
    QrText text(letters(QrText::MAX_LENGTH + 1).c_str());
    EXPECT_EQ(text.length(), QrText::MAX_LENGTH);
    text.append("b");
    text.append_escaped("b");
    EXPECT_EQ(shown(text), letters(QrText::MAX_LENGTH));
}

TEST(qr_text_escaped_fills_the_last_place)
{
    QrText plain(letters(QrText::MAX_LENGTH - 1).c_str());
    plain.append_escaped("bc");
    EXPECT_EQ(shown(plain), letters(QrText::MAX_LENGTH - 1) + "b");

    QrText pair(letters(QrText::MAX_LENGTH - 2).c_str());
    pair.append_escaped(";c");
    EXPECT_EQ(shown(pair), letters(QrText::MAX_LENGTH - 2) + "\\;");
}

TEST(qr_text_escaped_never_ends_in_half_a_pair)
{
    QrText text(letters(QrText::MAX_LENGTH - 1).c_str());
    text.append_escaped(";c");
    EXPECT_EQ(shown(text), letters(QrText::MAX_LENGTH - 1));
}

TEST(qr_device_text_without_network_has_name_and_mac)
{
    FakeWatch watch;
    watch.mac = { 0x00, 0x0A, 0xB1, 0xC2, 0xD3, 0xFF };
    EXPECT_EQ(shown(device_text(watch)), "Device:Watch\nMAC:00:0A:B1:C2:D3:FF");
}

TEST(qr_device_text_with_network_also_has_its_name_and_the_address)
{
    FakeWatch watch;
    watch.connect_to("Home;5", "192.168.100.200");
    EXPECT_EQ(shown(device_text(watch)),
                 "Device:Watch\nMAC:00:00:00:00:00:00\nSSID:Home;5\nIP:192.168.100.200");
}

TEST(qr_device_text_without_a_name_still_has_the_mac)
{
    FakeWatch watch;
    watch.name = "";
    EXPECT_EQ(shown(device_text(watch)), "Device:\nMAC:00:00:00:00:00:00");
}

TEST(qr_device_text_with_a_much_too_long_name_is_cut_off)
{
    FakeWatch watch;
    watch.name = letters(400);
    watch.connect_to("Home", "10.0.0.2");
    EXPECT_EQ(shown(device_text(watch)), "Device:" + letters(QrText::MAX_LENGTH - 7));
}

TEST(qr_wifi_text_without_network_says_so)
{
    EXPECT_EQ(shown(wifi_text(FakeWatch())), "WiFi is not connected");
}

TEST(qr_wifi_text_describes_a_network_without_password)
{
    EXPECT_EQ(wifi_code_for("Home 5G"), "WIFI:T:nopass;S:Home 5G;;");
    EXPECT_EQ(wifi_code_for(""), "WIFI:T:nopass;S:;;");
}

TEST(qr_wifi_text_escapes_separators_only)
{
    EXPECT_EQ(wifi_code_for("a\\b;c,d:e"), "WIFI:T:nopass;S:a\\\\b\\;c\\,d\\:e;;");
    EXPECT_EQ(wifi_code_for("\"Caf\xC3\xA9\""), "WIFI:T:nopass;S:\"Caf\xC3\xA9\";;");
}

TEST(qr_wifi_text_holds_the_longest_name_with_every_character_escaped)
{
    std::string escaped;
    for (int i = 0; i < 32; i++) escaped += "\\;";
    EXPECT_EQ(wifi_code_for(std::string(32, ';').c_str()), "WIFI:T:nopass;S:" + escaped + ";;");
}

TEST(qr_position_text_has_six_decimals)
{
    EXPECT_EQ(position_code_for(52.2296756, 21.0122287), "geo:52.229676,21.012229");
    EXPECT_EQ(position_code_for(0, 0), "geo:0.000000,0.000000");
}

TEST(qr_position_text_reaches_the_ends_of_the_world)
{
    EXPECT_EQ(position_code_for(-90, -180), "geo:-90.000000,-180.000000");
    EXPECT_EQ(position_code_for(90, 180), "geo:90.000000,180.000000");
}

TEST(qr_position_text_without_a_fix_says_so)
{
    EXPECT_EQ(shown(position_text(FakeWatch())), "GNSS fix is not available");
}

TEST(qr_position_text_in_a_build_without_gnss_says_so_and_does_not_ask)
{
    FakeWatch watch;
    watch.is_gnss_built_in = false;
    EXPECT_EQ(shown(position_text(watch)), "GNSS is disabled");
    EXPECT_EQ(watch.position_questions, 0);
}
#endif
