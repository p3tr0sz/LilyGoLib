#if defined(LIFECYCLE_HOST_TEST)
#include "core/app/app_past_names.h"

#include "tools/host_test.h"

TEST(past_name_hash_is_the_one_older_firmware_saved)
{
    EXPECT_EQ(app_text_hash(""), 2166136261u);          /* FNV-1a reference values */
    EXPECT_EQ(app_text_hash("a"), 0xE40C292Cu);
    EXPECT_EQ(app_text_hash("foobar"), 0xBF9CF968u);
    EXPECT_EQ(app_text_hash(nullptr), app_text_hash(""));
}

TEST(past_names_of_renamed_apps_lead_to_their_ids)
{
    EXPECT_STREQ(app_id_of_past_name("BLE Scan"), "ble-scan");
    EXPECT_STREQ(app_id_of_past_name("BLE Scanner"), "ble-scan");
    EXPECT_STREQ(app_id_of_past_name("Setting"), "settings");
    EXPECT_STREQ(app_id_of_past_name("Clock Tools"), "alarm");
    EXPECT_STREQ(app_id_of_past_name("IMU"), "motion-sensor");
    EXPECT_STREQ(app_id_of_past_name("Accel"), "motion-sensor");
    EXPECT_STREQ(app_id_of_past_name("File Manager"), "files");
    EXPECT_STREQ(app_id_of_past_name_hash(app_text_hash("QRCode")), "qr-code");
}

TEST(past_name_nobody_had_leads_nowhere)
{
    EXPECT_TRUE(app_id_of_past_name(nullptr) == nullptr);
    EXPECT_TRUE(app_id_of_past_name("") == nullptr);
    EXPECT_TRUE(app_id_of_past_name("ble scan") == nullptr);
    EXPECT_TRUE(app_id_of_past_name_hash(0) == nullptr);
    EXPECT_TRUE(app_id_of_past_name_hash(UINT32_MAX) == nullptr);
    EXPECT_TRUE(app_id_of_past_name_hash(app_text_hash("")) == nullptr);
}
#endif
