#if defined(LIFECYCLE_HOST_TEST)
#include "core/app/app_order_file.h"

#include "core/app/app_past_names.h"
#include "tools/host_test.h"

typedef std::vector<std::string> Ids;

TEST(order_file_reads_back_what_it_wrote)
{
    const Ids ids = { "ble-scan", "wifi", "i2c-scan" };
    EXPECT_TRUE(app_order_format(ids) == "{\"order\":[\"ble-scan\",\"wifi\",\"i2c-scan\"]}\n");
    const AppOrderText order = app_order_parse(app_order_format(ids));
    EXPECT_TRUE(order.is_whole);
    EXPECT_FALSE(order.has_old_entries);
    EXPECT_TRUE(order.ids == ids);
}

TEST(order_file_with_no_apps_is_whole)
{
    EXPECT_TRUE(app_order_format({}) == "{\"order\":[]}\n");
    EXPECT_TRUE(app_order_parse("{\"order\":[]}").is_whole);
    EXPECT_TRUE(app_order_parse(" { \"order\" : [ \"wifi\" ,\n \"nfc\" ] }").ids == (Ids{ "wifi", "nfc" }));
    EXPECT_TRUE(app_order_parse("{\"order\":[\r\n\t\"wifi\",\r\n\t\"nfc\"\r\n]}\r\n").ids == (Ids{ "wifi", "nfc" }));
}

TEST(order_file_of_older_firmware_becomes_ids)
{
    const std::string text = "{\"order\":[" + std::to_string(app_text_hash("File Manager")) + ",4294967295," +
                             std::to_string(app_text_hash("WiFi")) + "]}\n";
    const AppOrderText order = app_order_parse(text);
    EXPECT_TRUE(order.is_whole);
    EXPECT_TRUE(order.has_old_entries);
    EXPECT_TRUE(order.ids == (Ids{ "files", "wifi" }));
}

TEST(order_file_cut_off_anywhere_gives_nothing)
{
    const std::string whole = "{\"order\":[\"wifi\"," + std::to_string(app_text_hash("NFC")) + "]";
    for (size_t length = 0; length < whole.size(); length++) {
        const AppOrderText order = app_order_parse(whole.substr(0, length));
        EXPECT_FALSE(order.is_whole);
        EXPECT_TRUE(order.ids.empty());
        EXPECT_FALSE(order.has_old_entries);
    }
}

TEST(order_file_damaged_gives_nothing)
{
    const char *const damaged[] = {
        "\xff\xff\xff\xff", "null", "{\"orders\":[\"wifi\"]}", "{\"order\":\"wifi\"}", "{\"order\":[\"wifi\",]}",
        "{\"order\":[\"wifi\" \"nfc\"]}", "{\"order\":[\"wi\\\"fi\"]}", "{\"order\":[\"wi\\\\fi\"]}", "{\"order\":[-1]}",
        "{\"order\":[1.5]}",
        "{\"order\":[4294967296]}", "{\"order\":[99999999999999999999999999]}", "{\"order\":[[\"wifi\"]]}",
    };
    for (const char *text : damaged) {
        EXPECT_FALSE(app_order_parse(text).is_whole);
        EXPECT_TRUE(app_order_parse(text).ids.empty());
    }
    EXPECT_FALSE(app_order_parse(std::string("{\"order\":[\0]}", 13)).is_whole);
}
#endif
