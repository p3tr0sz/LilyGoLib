#if defined(LIFECYCLE_HOST_TEST)
#include "core/app/app_category.h"

#include "tools/host_test.h"

TEST(category_every_one_has_its_own_name)
{
    for (const AppCategory a : APP_CATEGORIES) {
        EXPECT_TRUE(strlen(app_category_name(a)) > 0);
        for (const AppCategory b : APP_CATEGORIES) {
            if (a != b) EXPECT_TRUE(strcmp(app_category_name(a), app_category_name(b)) != 0);
        }
    }
}

/* One that is not in the list would hide its apps. */
TEST(category_every_one_is_in_the_list_once)
{
    EXPECT_EQ(APP_CATEGORY_COUNT, static_cast<uint32_t>(AppCategory::System) + 1);
    for (uint32_t i = 0; i < APP_CATEGORY_COUNT; i++) EXPECT_EQ(static_cast<uint32_t>(APP_CATEGORIES[i]), i);
}
#endif
