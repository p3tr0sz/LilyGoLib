#if defined(LIFECYCLE_HOST_TEST)
#include "core/app/app_registry.h"

#include "app_fixture.h"
#include "tools/host_test.h"

#include <string>
#include <vector>

using AddResult = AppRegistry::AddResult;

namespace {

AddResult add_with_id(const char *id)
{
    AppRegistry registry;
    const AppDescription app = fixture_app(id);
    return registry.add(app);
}

/* Descriptions with ids app-0, app-1, …; they point into `ids`, so the object stays where it is. */
struct ManyApps {
    explicit ManyApps(size_t count)
    {
        for (size_t i = 0; i < count; i++) ids.push_back("app-" + std::to_string(i));
        for (const std::string &id : ids) apps.push_back(fixture_app(id.c_str()));
    }
    ManyApps(const ManyApps &) = delete;

    std::vector<std::string> ids;
    std::vector<AppDescription> apps;
};

}   // namespace

TEST(registry_empty_has_nothing_to_find)
{
    const AppRegistry registry;
    EXPECT_EQ(registry.count(), 0u);
    EXPECT_TRUE(registry.at(0) == nullptr);
    EXPECT_TRUE(registry.find("wifi") == nullptr);
    EXPECT_TRUE(registry.find_by_name("WiFi") == nullptr);
}

TEST(registry_keeps_the_order_and_finds_by_id_and_name)
{
    AppRegistry registry;
    const AppDescription first = fixture_app("zebra", "Zebra");
    const AppDescription second = fixture_app("ant", "Ant");
    EXPECT_EQ(registry.add(first), AddResult::Added);
    EXPECT_EQ(registry.add(second), AddResult::Added);
    EXPECT_EQ(registry.count(), 2u);
    EXPECT_TRUE(registry.at(0) == &first);
    EXPECT_TRUE(registry.at(1) == &second);
    EXPECT_TRUE(registry.at(2) == nullptr);
    EXPECT_TRUE(registry.find("ant") == &second);
    EXPECT_TRUE(registry.find_by_name("Zebra") == &first);
}

TEST(registry_lookup_of_null_unknown_and_empty_finds_nothing)
{
    AppRegistry registry;
    const AppDescription app = fixture_app("wifi", "WiFi");
    registry.add(app);
    EXPECT_TRUE(registry.find(nullptr) == nullptr);
    EXPECT_TRUE(registry.find("") == nullptr);
    EXPECT_TRUE(registry.find("wifi-tools") == nullptr);
    EXPECT_TRUE(registry.find("WiFi") == nullptr);
    EXPECT_TRUE(registry.find_by_name(nullptr) == nullptr);
    EXPECT_TRUE(registry.find_by_name("") == nullptr);
    EXPECT_TRUE(registry.find_by_name("wifi") == nullptr);
}

TEST(registry_takes_exactly_its_capacity)
{
    const ManyApps many(AppRegistry::CAPACITY);
    AppRegistry registry;
    for (const AppDescription &app : many.apps) EXPECT_EQ(registry.add(app), AddResult::Added);
    EXPECT_EQ(registry.count(), AppRegistry::CAPACITY);
    EXPECT_TRUE(registry.at(AppRegistry::CAPACITY - 1) == &many.apps.back());
    EXPECT_TRUE(registry.at(AppRegistry::CAPACITY) == nullptr);
}

TEST(registry_refuses_one_more_than_its_capacity)
{
    const ManyApps many(AppRegistry::CAPACITY + 1);
    AppRegistry registry;
    for (size_t i = 0; i < AppRegistry::CAPACITY; i++) registry.add(many.apps[i]);
    EXPECT_EQ(registry.add(many.apps.back()), AddResult::Full);
    EXPECT_EQ(registry.count(), AppRegistry::CAPACITY);
    EXPECT_TRUE(registry.find(many.apps.back().id) == nullptr);
    EXPECT_EQ(registry.add(many.apps.front()), AddResult::DuplicateId);
}

TEST(registry_keeps_the_first_of_two_with_the_same_id)
{
    AppRegistry registry;
    const AppDescription first = fixture_app("wifi", "First");
    const AppDescription second = fixture_app("wifi", "Second");
    EXPECT_EQ(registry.add(first), AddResult::Added);
    EXPECT_EQ(registry.add(second), AddResult::DuplicateId);
    EXPECT_EQ(registry.count(), 1u);
    EXPECT_TRUE(registry.find("wifi") == &first);
}

TEST(registry_id_may_have_32_characters_but_not_33)
{
    const std::string longest(32, 'a');
    const std::string too_long(33, 'a');
    EXPECT_EQ(add_with_id(longest.c_str()), AddResult::Added);
    EXPECT_EQ(add_with_id(too_long.c_str()), AddResult::Incomplete);
    EXPECT_EQ(add_with_id("a"), AddResult::Added);
}

TEST(registry_refuses_ids_with_other_characters)
{
    const char *const invalid[] = { "WiFi", "wi fi", "wi_fi", "wifi!", "wi/fi", "wi\"fi", "wi\xc3\xa9", " wifi" };
    for (const char *id : invalid) EXPECT_EQ(add_with_id(id), AddResult::Incomplete);
    EXPECT_EQ(add_with_id("i2c-scan"), AddResult::Added);
}

TEST(registry_refuses_a_description_with_a_null_or_empty_field)
{
    const AppDescription whole = fixture_app("whole");
    std::vector<AppDescription> broken(8, whole);
    broken[0].id = nullptr;
    broken[1].id = "";
    broken[2].name = nullptr;
    broken[3].name = "";
    broken[4].summary = nullptr;
    broken[5].summary = "";
    broken[6].icon = nullptr;
    broken[7] = AppDescription{};
    AppRegistry registry;
    for (const AppDescription &app : broken) EXPECT_EQ(registry.add(app), AddResult::Incomplete);
    EXPECT_EQ(registry.count(), 0u);
}

TEST(registry_left_out_app_without_create_is_not_available)
{
    AppDescription app = fixture_app("nes");
    app.create = nullptr;
    app.icon = nullptr;
    app.is_available = fixture_never_available;
    AppRegistry registry;
    EXPECT_EQ(registry.add(app), AddResult::NotAvailable);
    EXPECT_EQ(registry.count(), 0u);
}

TEST(registry_app_without_create_or_a_reason_is_incomplete)
{
    AppDescription app = fixture_app("nes");
    app.create = nullptr;
    AppRegistry registry;
    EXPECT_EQ(registry.add(app), AddResult::Incomplete);
    app.is_available = [] { return true; };
    EXPECT_EQ(registry.add(app), AddResult::Incomplete);
}

TEST(registry_has_a_different_text_for_every_result)
{
    const AddResult results[] = { AddResult::Added, AddResult::NotAvailable, AddResult::Incomplete,
                                  AddResult::DuplicateId, AddResult::Full };
    for (const AddResult a : results) {
        EXPECT_TRUE(strlen(app_add_result_text(a)) > 0);
        for (const AddResult b : results) {
            if (a != b) EXPECT_TRUE(strcmp(app_add_result_text(a), app_add_result_text(b)) != 0);
        }
    }
}
#endif
