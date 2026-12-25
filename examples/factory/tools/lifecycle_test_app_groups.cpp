#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_app_groups.cpp
 * @brief Host tests for app_groups: the app list's categories and the apps of one category.
 */
#include "host_test.h"

#include "../lifecycle/app_groups.h"

static const char *const ORDER[] = { "WiFi", "Bluetooth", "RF", "Tools" };
/*                                   0       1        2      3       4     5 */
static const char *const APPS[] = { "Tools", "WiFi", "RF", "WiFi", "RF", "WiFi" };

TEST(groups_are_the_categories_that_have_apps_in_the_named_order)
{
    app_group_t groups[8];
    uint32_t n = app_groups_list(APPS, 6, ORDER, 4, groups, 8);
    EXPECT_TRUE(n == 3);                       /* no Bluetooth app: no Bluetooth group */
    EXPECT_STREQ("WiFi", groups[0].category);
    EXPECT_STREQ("RF", groups[1].category);
    EXPECT_STREQ("Tools", groups[2].category);
}

TEST(a_group_counts_its_apps_and_names_its_first)
{
    app_group_t groups[8];
    app_groups_list(APPS, 6, ORDER, 4, groups, 8);
    EXPECT_TRUE(groups[0].apps == 3 && groups[0].first == 1);
    EXPECT_TRUE(groups[1].apps == 2 && groups[1].first == 2);
    EXPECT_TRUE(groups[2].apps == 1 && groups[2].first == 0);
}

TEST(groups_stop_at_the_room_given)
{
    app_group_t groups[2];
    EXPECT_TRUE(app_groups_list(APPS, 6, ORDER, 4, groups, 2) == 2);
}

TEST(an_app_with_no_category_or_an_unnamed_one_is_in_no_group)
{
    static const char *const apps[] = { NULL, "Mystery", "RF" };
    app_group_t groups[8];
    uint32_t n = app_groups_list(apps, 3, ORDER, 4, groups, 8);
    EXPECT_TRUE(n == 1);
    EXPECT_TRUE(groups[0].apps == 1 && groups[0].first == 2);
}

TEST(no_apps_no_groups)
{
    app_group_t groups[8];
    EXPECT_TRUE(app_groups_list(APPS, 0, ORDER, 4, groups, 8) == 0);
}

TEST(members_are_the_categorys_apps_in_list_order)
{
    uint32_t members[8];
    EXPECT_TRUE(app_group_members(APPS, 6, "WiFi", members, 8) == 3);
    EXPECT_TRUE(members[0] == 1 && members[1] == 3 && members[2] == 5);
    EXPECT_TRUE(app_group_members(APPS, 6, "Bluetooth", members, 8) == 0);
    EXPECT_TRUE(app_group_members(APPS, 6, "WiFi", members, 2) == 2);
}

TEST(category_names_are_compared_as_text)
{
    char wifi[] = "WiFi";                      /* not the pointer the apps hold */
    uint32_t members[8];
    EXPECT_TRUE(app_group_members(APPS, 6, wifi, members, 8) == 3);
}

TEST(reordering_a_category_moves_only_its_apps_within_its_own_places)
{
    uint32_t ids[] = { 10, 11, 12, 13, 14, 15 };
    const uint32_t wifi_new[] = { 15, 11, 13 };
    app_group_reorder(ids, APPS, 6, "WiFi", wifi_new, 3);
    const uint32_t want[] = { 10, 15, 12, 11, 14, 13 };
    EXPECT_TRUE(memcmp(ids, want, sizeof(want)) == 0);
}

TEST(reordering_a_category_with_no_apps_changes_nothing)
{
    uint32_t ids[] = { 10, 11, 12, 13, 14, 15 };
    const uint32_t none[] = { 99 };
    app_group_reorder(ids, APPS, 6, "Bluetooth", none, 1);
    const uint32_t want[] = { 10, 11, 12, 13, 14, 15 };
    EXPECT_TRUE(memcmp(ids, want, sizeof(want)) == 0);
}

#endif /* LIFECYCLE_HOST_TEST */
