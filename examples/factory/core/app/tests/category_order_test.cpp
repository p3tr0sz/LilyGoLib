#if defined(LIFECYCLE_HOST_TEST)
#include "core/app/category_order.h"

#include "tools/host_test.h"

namespace {

typedef std::vector<std::string> Ids;

Ids shown(const Ids &saved)
{
    Ids names;
    for (const char *name : categories_in_order(saved)) names.push_back(name);
    return names;
}

const Ids OF_THE_FIRMWARE = { "WiFi", "Bluetooth", "RF", "IR", "NFC", "GNSS", "Sensors", "Media", "Clock", "Security",
                              "Storage", "Tools", "Hardware", "System" };

struct Storage final : AppOrderStorage {
    FileState read_file(std::string &) override { return FileState::Missing; }
    bool write_file(const std::string &text) override
    {
        if (is_writable) file = text;
        return is_writable;
    }
    std::vector<uint32_t> read_before_files() override { return {}; }
    std::string file;
    bool is_writable = true;
};

}   // namespace

TEST(categories_never_arranged_are_in_the_order_of_the_firmware)
{
    EXPECT_TRUE(shown({}) == OF_THE_FIRMWARE);
}

TEST(categories_saved_come_first_and_new_ones_join_at_the_end)
{
    const Ids names = shown({ "Tools", "Clock" });
    EXPECT_EQ(names.size(), OF_THE_FIRMWARE.size());
    EXPECT_TRUE(names[0] == "Tools" && names[1] == "Clock" && names[2] == "WiFi" && names.back() == "System");
}

TEST(categories_unknown_or_repeated_in_the_file_are_skipped)
{
    const Ids names = shown({ "USB", "Clock", "", "Clock", "clock" });
    EXPECT_EQ(names.size(), OF_THE_FIRMWARE.size());
    EXPECT_TRUE(names[0] == "Clock" && names[1] == "WiFi");
}

TEST(category_without_apps_now_stays_behind_its_neighbour)
{
    Ids rows = OF_THE_FIRMWARE;
    rows.erase(rows.begin() + 3);               /* IR, behind RF */
    std::swap(rows[0], rows[2]);                /* RF first */
    const Ids names = shown(category_order_after_arranging({}, rows));
    EXPECT_TRUE(names[0] == "RF" && names[1] == "IR" && names[2] == "Bluetooth" && names[3] == "WiFi");
}

TEST(categories_arranged_twice_the_same_way_stay_the_same)
{
    const Ids once = category_order_after_arranging({}, { "System", "WiFi" });
    EXPECT_TRUE(category_order_after_arranging(once, { "System", "WiFi" }) == once);
    EXPECT_TRUE(category_order_after_arranging(once, {}) == once);
}

TEST(categories_arranged_are_saved_and_say_when_they_were_not)
{
    Storage storage;
    AppOrderStore order(storage);
    const char *const rows[] = { "Clock", "WiFi" };
    EXPECT_TRUE(save_arranged_categories(order, rows, 2));
    EXPECT_EQ(storage.file.find("{\"order\":[\"Clock\","), 0u);
    storage.is_writable = false;
    const char *const other[] = { "WiFi", "Clock" };
    EXPECT_FALSE(save_arranged_categories(order, other, 2));
    EXPECT_TRUE(shown(order.ids())[0] == "WiFi");
}
#endif
