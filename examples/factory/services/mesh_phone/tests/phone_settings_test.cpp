#if defined(LIFECYCLE_HOST_TEST)
#include "phone_side.h"
#include "services/mesh_phone/phone_settings.h"

using namespace mesh_phone;

static std::string config(uint32_t kind)
{
    uint8_t bytes[LONGEST_MESSAGE];
    return text_of(bytes, write_config(kind, mesh::long_fast_in_europe(), { bytes, sizeof(bytes) }));
}

TEST(phone_settings_every_kind_is_there_also_an_empty_one)
{
    for (uint32_t kind = 1; kind <= CONFIG_KINDS; kind++) EXPECT_TRUE(field_in(config(kind), kind));
}

TEST(phone_settings_have_a_time_zone_or_the_app_would_write_one)
{
    EXPECT_FALSE(bytes_in(bytes_in(config(1), 1), 11).empty());
}

TEST(phone_settings_say_the_region_and_preset)
{
    const std::string lora = bytes_in(config(6), 6);
    EXPECT_EQ(number_in(lora, 1), 1u);
    EXPECT_EQ(number_in(lora, 7), 3u);
    EXPECT_EQ(number_in(lora, 10), 27u);
}

TEST(phone_settings_leave_out_modules_that_the_app_asks_more_of)
{
    EXPECT_FALSE(has_module_config(0));
    EXPECT_TRUE(has_module_config(1));
    EXPECT_FALSE(has_module_config(3));
    EXPECT_FALSE(has_module_config(7));
    EXPECT_TRUE(has_module_config(MODULE_KINDS));
    EXPECT_FALSE(has_module_config(MODULE_KINDS + 1));
}

/* The app compares what stands before the last dot with 2.5.14, and waits for an answer to its heartbeats from 2.7.4 on. */
TEST(phone_settings_version_has_three_numbers_and_an_ending)
{
    const std::string version = PROTOCOL_VERSION;
    EXPECT_TRUE(version.substr(0, version.rfind('.')) == "2.7.27");
}

#endif
