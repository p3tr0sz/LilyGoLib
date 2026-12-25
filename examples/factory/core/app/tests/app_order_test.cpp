#if defined(LIFECYCLE_HOST_TEST)
#include "core/app/app_order.h"

#include "app_fixture.h"
#include "core/app/app_past_names.h"
#include "tools/host_test.h"

namespace {

typedef std::vector<std::string> Ids;

struct ThreeApps {
    ThreeApps()
    {
        registry.add(wifi);
        registry.add(scan);
        registry.add(alarm);
    }

    Ids in_order(const Ids &order, size_t max = AppRegistry::CAPACITY) const
    {
        const AppDescription *out[AppRegistry::CAPACITY] = {};
        const size_t count = apps_in_order(registry, order, out, max);
        Ids ids;
        for (size_t i = 0; i < count; i++) ids.push_back(out[i]->id);
        return ids;
    }

    const AppDescription wifi = fixture_app("wifi", "WiFi");
    const AppDescription scan = fixture_app("ble-scan", "Renamed Since");
    const AppDescription alarm = fixture_app("alarm", "Alarm");
    AppRegistry registry;
};

}   // namespace

TEST(order_from_hashes_knows_renamed_apps_and_drops_unknown_ones)
{
    const uint32_t saved[] = { app_text_hash("QRCode"), 12345, app_text_hash("BLE Scanner"), app_text_hash("WiFi") };
    EXPECT_TRUE(app_order_from_hashes(saved, 4) == (Ids{ "qr-code", "ble-scan", "wifi" }));
    EXPECT_TRUE(app_order_from_hashes(nullptr, 0).empty());
}

TEST(order_never_saved_is_the_registered_one)
{
    EXPECT_TRUE(ThreeApps().in_order({}) == (Ids{ "wifi", "ble-scan", "alarm" }));
}

TEST(order_saved_is_kept)
{
    EXPECT_TRUE(ThreeApps().in_order({ "alarm", "ble-scan", "wifi" }) == (Ids{ "alarm", "ble-scan", "wifi" }));
}

TEST(order_apps_missing_from_it_join_at_the_end_as_registered)
{
    EXPECT_TRUE(ThreeApps().in_order({ "alarm" }) == (Ids{ "alarm", "wifi", "ble-scan" }));
}

TEST(order_unknown_and_repeated_entries_are_skipped)
{
    EXPECT_TRUE(ThreeApps().in_order({ "alarm", "gone", "alarm", "", "wifi" }) ==
                (Ids{ "alarm", "wifi", "ble-scan" }));
}

TEST(order_never_writes_past_the_room_it_has)
{
    EXPECT_TRUE(ThreeApps().in_order({ "alarm" }, 2) == (Ids{ "alarm", "wifi" }));
    EXPECT_TRUE(ThreeApps().in_order({ "alarm" }, 0).empty());
}

TEST(order_of_an_empty_registry_is_empty)
{
    const AppRegistry nothing;
    const AppDescription *out[1] = {};
    EXPECT_EQ(apps_in_order(nothing, { "wifi" }, out, 1), 0u);
}

TEST(face_corner_finds_its_app_by_id_whatever_its_name_is_now)
{
    const ThreeApps apps;
    EXPECT_TRUE(app_of_saved_hash(apps.registry, app_text_hash("ble-scan")) == &apps.scan);
}

TEST(face_corner_saved_by_older_firmware_still_finds_its_app)
{
    const ThreeApps apps;
    EXPECT_TRUE(app_of_saved_hash(apps.registry, app_text_hash("BLE Scan")) == &apps.scan);
    EXPECT_TRUE(app_of_saved_hash(apps.registry, app_text_hash("Clock Tools")) == &apps.alarm);
}

TEST(face_corner_without_an_app_of_this_watch_finds_none)
{
    const ThreeApps apps;
    EXPECT_TRUE(app_of_saved_hash(apps.registry, 0) == nullptr);
    EXPECT_TRUE(app_of_saved_hash(apps.registry, 12345) == nullptr);
    EXPECT_TRUE(app_of_saved_hash(apps.registry, app_text_hash("NFC")) == nullptr);
    EXPECT_TRUE(app_of_saved_hash(AppRegistry(), app_text_hash("wifi")) == nullptr);
}
#endif
