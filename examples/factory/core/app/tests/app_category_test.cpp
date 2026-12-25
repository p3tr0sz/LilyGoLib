#if defined(LIFECYCLE_HOST_TEST)
#include "core/app/app_category.h"

#include "tools/host_test.h"

TEST(category_every_one_has_its_own_name)
{
    const AppCategory all[] = {
        AppCategory::WiFi, AppCategory::Bluetooth, AppCategory::RF, AppCategory::IR, AppCategory::NFC,
        AppCategory::USB, AppCategory::GNSS, AppCategory::Sensors, AppCategory::Media, AppCategory::Clock,
        AppCategory::Security, AppCategory::Tools,
    };
    for (const AppCategory a : all) {
        EXPECT_TRUE(strlen(app_category_name(a)) > 0);
        for (const AppCategory b : all) {
            if (a != b) EXPECT_TRUE(strcmp(app_category_name(a), app_category_name(b)) != 0);
        }
    }
}
#endif
