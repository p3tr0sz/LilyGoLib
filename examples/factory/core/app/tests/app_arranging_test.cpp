#if defined(LIFECYCLE_HOST_TEST)
#include "core/app/app_arranging.h"

#include "app_fixture.h"
#include "core/app/app_order.h"
#include "tools/host_test.h"

namespace {

typedef std::vector<std::string> Ids;

AppDescription app_in(AppCategory category, const char *id)
{
    AppDescription app = fixture_app(id, id);
    app.category = category;
    return app;
}

/* The firmware's list: four sensors with apps of other categories among them. */
const AppDescription wifi = app_in(AppCategory::WiFi, "wifi");
const AppDescription compass = app_in(AppCategory::Sensors, "compass");
const AppDescription pulse = app_in(AppCategory::Sensors, "pulse");
const AppDescription power = app_in(AppCategory::Tools, "power");
const AppDescription heat = app_in(AppCategory::Sensors, "heat");
const AppDescription motion = app_in(AppCategory::Sensors, "motion");
const AppDescription *const KNOWN[] = { &wifi, &compass, &pulse, &power, &heat, &motion };
const size_t KNOWN_COUNT = sizeof(KNOWN) / sizeof(KNOWN[0]);

Ids arrange(const Ids &saved, const std::vector<const AppDescription *> &rows)
{
    return app_order_after_arranging(saved, KNOWN, KNOWN_COUNT, rows);
}

/* What the list shows of a saved order when the watch has these apps. */
Ids shown(const Ids &saved, const std::vector<const AppDescription *> &present)
{
    AppRegistry registry;
    for (const AppDescription *app : present) registry.add(*app);
    const AppDescription *out[AppRegistry::CAPACITY] = {};
    const size_t count = apps_in_order(registry, saved, out, AppRegistry::CAPACITY);
    Ids ids;
    for (size_t i = 0; i < count; i++) ids.push_back(out[i]->id);
    return ids;
}

const Ids SENSORS_ONLY = { "compass", "pulse", "heat", "motion" };

}   // namespace

TEST(arranging_with_every_app_there_saves_the_rows)
{
    EXPECT_TRUE(arrange(SENSORS_ONLY, { &motion, &heat, &pulse, &compass }) ==
                (Ids{ "motion", "heat", "pulse", "compass", "wifi", "power" }));
}

TEST(arranging_keeps_an_absent_app_that_was_first_in_front)
{
    EXPECT_TRUE(arrange({ "pulse", "compass", "heat", "motion", "wifi", "power" }, { &motion, &compass, &heat }) ==
                (Ids{ "pulse", "motion", "compass", "heat", "wifi", "power" }));
}

TEST(arranging_keeps_an_absent_app_in_the_middle_between_its_neighbours)
{
    EXPECT_TRUE(arrange({ "compass", "pulse", "heat", "motion", "wifi", "power" }, { &motion, &compass, &heat }) ==
                (Ids{ "motion", "compass", "pulse", "heat", "wifi", "power" }));
}

TEST(arranging_keeps_an_absent_app_that_was_last_behind_its_neighbour)
{
    EXPECT_TRUE(arrange({ "compass", "heat", "motion", "pulse", "wifi", "power" }, { &heat, &compass, &motion }) ==
                (Ids{ "heat", "compass", "motion", "pulse", "wifi", "power" }));
}

TEST(arranging_moves_an_absent_app_along_with_the_app_it_was_behind)
{
    EXPECT_TRUE(arrange({ "compass", "pulse", "heat", "motion", "wifi", "power" }, { &heat, &motion, &compass }) ==
                (Ids{ "heat", "motion", "compass", "pulse", "wifi", "power" }));
}

TEST(arranging_keeps_several_absent_apps_in_a_row_together_and_in_order)
{
    EXPECT_TRUE(arrange({ "compass", "heat", "pulse", "motion", "wifi", "power" }, { &motion, &compass }) ==
                (Ids{ "motion", "compass", "heat", "pulse", "wifi", "power" }));
    EXPECT_TRUE(arrange({ "heat", "pulse", "compass", "motion", "wifi", "power" }, { &motion, &compass }) ==
                (Ids{ "heat", "pulse", "motion", "compass", "wifi", "power" }));
}

TEST(arranging_with_one_app_left_changes_nothing)
{
    const Ids saved = { "compass", "pulse", "heat", "motion", "wifi", "power" };
    EXPECT_TRUE(arrange(saved, { &heat }) == saved);
}

TEST(arranging_with_every_app_absent_changes_nothing)
{
    EXPECT_TRUE(arrange(SENSORS_ONLY, {}) == SENSORS_ONLY);
    EXPECT_TRUE(arrange({}, {}).empty());
}

TEST(arranging_keeps_an_id_no_app_has_where_it_was)
{
    EXPECT_TRUE(arrange({ "compass", "gone", "heat", "motion", "", "pulse", "wifi", "power" },
                        { &motion, &compass, &heat, &pulse }) ==
                (Ids{ "motion", "gone", "compass", "heat", "", "pulse", "wifi", "power" }));
}

TEST(arranging_for_the_first_time_starts_from_the_order_of_the_firmware)
{
    EXPECT_TRUE(arrange({}, { &heat, &compass, &motion }) ==
                (Ids{ "wifi", "heat", "compass", "power", "pulse", "motion" }));
}

TEST(arranging_leaves_every_other_category_in_its_place)
{
    const Ids saved = { "motion", "power", "compass", "wifi", "pulse", "heat" };
    EXPECT_TRUE(arrange(saved, { &heat, &pulse, &compass, &motion }) ==
                (Ids{ "heat", "power", "pulse", "wifi", "compass", "motion" }));
    EXPECT_TRUE(arrange(saved, { &power }) == saved);
}

/* Its neighbour is the one the person sees in the category, not the one in the whole list. */
TEST(arranging_does_not_take_an_app_of_another_category_for_the_neighbour)
{
    EXPECT_TRUE(arrange({ "compass", "wifi", "pulse", "heat", "motion", "power" }, { &motion, &compass, &heat }) ==
                (Ids{ "motion", "wifi", "compass", "pulse", "heat", "power" }));
}

TEST(arranging_an_app_the_firmware_does_not_know_loses_nothing)
{
    const AppDescription package = app_in(AppCategory::Sensors, "package");
    EXPECT_TRUE(arrange(SENSORS_ONLY, { &package, &compass, &heat, &motion }) ==
                (Ids{ "package", "compass", "pulse", "heat", "wifi", "power", "motion" }));
}

TEST(arranging_drops_the_second_of_two_equal_entries)
{
    EXPECT_TRUE(arrange({ "heat", "compass", "heat", "pulse", "motion", "wifi", "power" },
                        { &compass, &heat, &pulse, &motion }) ==
                (Ids{ "compass", "heat", "pulse", "motion", "wifi", "power" }));
}

TEST(arranging_again_without_a_change_gives_the_same_order)
{
    const Ids once = arrange({}, { &motion, &compass, &heat });
    EXPECT_TRUE(arrange(once, { &motion, &compass, &heat }) == once);
}

TEST(arranged_without_an_app_shows_it_in_its_place_when_it_is_back)
{
    const Ids saved = arrange({}, { &heat, &motion, &compass });
    EXPECT_TRUE(shown(saved, { &wifi, &compass, &power, &heat, &motion }) ==
                (Ids{ "wifi", "heat", "motion", "power", "compass" }));
    EXPECT_TRUE(shown(saved, { &wifi, &compass, &pulse, &power, &heat, &motion }) ==
                (Ids{ "wifi", "heat", "motion", "power", "compass", "pulse" }));
}
#endif
