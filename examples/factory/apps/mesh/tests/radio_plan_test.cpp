#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  radio_plan_test.cpp
 * @brief The frequency, checked with the ones Meshtastic publishes for other regions too.
 */
#include "apps/mesh/domain/radio_plan.h"

#include "tools/host_test.h"

using namespace mesh;

TEST(mesh_long_fast_in_europe_is_where_the_other_nodes_are)
{
    const RadioPlan plan = long_fast_in_europe();
    EXPECT_EQ(plan.frequency_khz, 869525u);
    EXPECT_EQ(plan.modem.bandwidth_khz, 250);
    EXPECT_EQ(plan.modem.spreading_factor, 11);
    EXPECT_EQ(plan.modem.coding_rate, 5);
    EXPECT_EQ(plan.modem.preamble_symbols, 16);
    EXPECT_EQ(plan.modem.sync_word, 0x2B);
    EXPECT_EQ(plan.region.duty_cycle_percent, 10);
}

TEST(mesh_slot_follows_from_the_name_of_the_channel)
{
    const Modem modem = long_fast_in_europe().modem;
    EXPECT_EQ(slot_frequency_khz({ 902000, 928000, 100, 30 }, modem, "LongFast"), 906875u);
    EXPECT_EQ(slot_frequency_khz({ 433000, 434000, 10, 10 }, modem, "LongFast"), 433875u);
}
#endif
