#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  air_time_test.cpp
 * @brief Times worked out by hand with the formula of the data sheet.
 */
#include "apps/mesh/domain/air_time.h"

#include "tools/host_test.h"

using namespace mesh;

TEST(mesh_air_time_of_long_fast)
{
    const Modem modem = long_fast_in_europe().modem;
    EXPECT_EQ(air_time_ms(modem, 0), 232u);
    EXPECT_EQ(air_time_ms(modem, 20), 396u);
    EXPECT_EQ(air_time_ms(modem, 100), 1010u);
    EXPECT_EQ(air_time_ms(modem, 255), 2157u);
}

TEST(mesh_air_time_of_slow_symbols_counts_two_bits_less)
{
    EXPECT_EQ(air_time_ms({ 125, 12, 8, 8, 0x12 }, 50), 3285u);
}
#endif
