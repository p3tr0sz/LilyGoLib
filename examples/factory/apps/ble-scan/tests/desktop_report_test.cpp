#if defined(LIFECYCLE_HOST_TEST)
#include "apps/ble-scan/application/desktop_report.h"

#include "tools/host_test.h"

using namespace ble_scan;

static std::string name_in_report(const std::string &name)
{
    DesktopScanResult result;
    result.devices.resize(1);
    result.devices[0].name = name;
    const std::string json = desktop_report(result);
    const size_t from = json.find("\"name\":") + 7;
    return json.substr(from, json.find(",\"rssi\"") - from);
}

TEST(ble_desktop_report_before_the_first_scan)
{
    EXPECT_EQ(desktop_report(DesktopScanResult()), "{\"scanning\":false,\"outcome\":null,\"ts\":null,\"devices\":[]}");
}

TEST(ble_desktop_report_of_two_devices)
{
    DesktopScanResult result;
    result.is_scanning = true;
    result.outcome = DesktopScanOutcome::Complete;
    result.ended_at = 1766700000;
    result.devices = { { "c8:2b:96:11:04:7e", "Mi Band 7", "5701", -63, true, { "0xfee0", "0x110e" } },
                       { "7a:10:c3:55:9e:02", "", "", -88, false, {} } };
    EXPECT_EQ(desktop_report(result),
              "{\"scanning\":true,\"outcome\":\"complete\",\"ts\":1766700000,\"devices\":["
              "{\"addr\":\"c8:2b:96:11:04:7e\",\"name\":\"Mi Band 7\",\"rssi\":-63,\"connectable\":true,"
              "\"mfr\":\"5701\",\"services\":[\"0xfee0\",\"0x110e\"]},"
              "{\"addr\":\"7a:10:c3:55:9e:02\",\"name\":\"\",\"rssi\":-88,\"connectable\":false,"
              "\"mfr\":\"\",\"services\":[]}]}");
}

TEST(ble_desktop_report_keeps_a_valid_name_byte_for_byte)
{
    for (const char *name : { "Lamp", "Caf\xC3\xA9", "\xE2\x82\xAC", "\xED\x9F\xBF", "\xEE\x80\x80", "\xF0\x9F\x98\x80",
                              "\xF4\x8F\xBF\xBF", "\xC2\x80", "\xE0\xA0\x80", "\x7F" }) {
        EXPECT_EQ(name_in_report(name), "\"" + std::string(name) + "\"");
    }
}

TEST(ble_desktop_report_replaces_every_byte_that_is_no_utf8)
{
    const std::string X = "\xEF\xBF\xBD";
    EXPECT_EQ(name_in_report("a\xFF"), "\"a" + X + "\"");
    EXPECT_EQ(name_in_report("\x80z"), "\"" + X + "z\"");
    EXPECT_EQ(name_in_report("\xC3"), "\"" + X + "\"");                     /* cut off */
    EXPECT_EQ(name_in_report("\xE2\x82"), "\"" + X + X + "\"");
    EXPECT_EQ(name_in_report("\xF0\x9F\x98"), "\"" + X + X + X + "\"");
    EXPECT_EQ(name_in_report("\xE2\x82z"), "\"" + X + X + "z\"");
    EXPECT_EQ(name_in_report("\xC0\xAF"), "\"" + X + X + "\"");             /* longer than needed */
    EXPECT_EQ(name_in_report("\xE0\x9F\xBF"), "\"" + X + X + X + "\"");
    EXPECT_EQ(name_in_report("\xF0\x8F\xBF\xBF"), "\"" + X + X + X + X + "\"");
    EXPECT_EQ(name_in_report("\xED\xA0\x80"), "\"" + X + X + X + "\"");     /* a surrogate */
    EXPECT_EQ(name_in_report("\xF4\x90\x80\x80"), "\"" + X + X + X + X + "\"");     /* past the last character */
    EXPECT_EQ(name_in_report("\xF5\xC3\xA9"), "\"" + X + "\xC3\xA9\"");
}

TEST(ble_desktop_report_escapes_what_json_needs_escaped)
{
    EXPECT_EQ(name_in_report("a\"b\\c\n\r\t\x01\x1F"), "\"a\\\"b\\\\c\\n\\r\\t\\u0001\\u001f\"");
}

TEST(ble_desktop_report_ends_a_name_at_a_zero)
{
    EXPECT_EQ(name_in_report(std::string("Lamp\0\0x", 7)), "\"Lamp\"");
    EXPECT_EQ(name_in_report(std::string("\0", 1)), "\"\"");
}
#endif
