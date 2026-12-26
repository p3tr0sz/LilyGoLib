#if defined(LIFECYCLE_HOST_TEST)
#include "apps/ble-scanner/domain/signal_strength.h"

#include "tools/host_test.h"

using namespace ble_scanner;

TEST(ble_signal_has_four_strengths)
{
    EXPECT_TRUE(strength_of(127) == SignalStrength::Strong);
    EXPECT_TRUE(strength_of(-55) == SignalStrength::Strong);
    EXPECT_TRUE(strength_of(-56) == SignalStrength::Good);
    EXPECT_TRUE(strength_of(-72) == SignalStrength::Good);
    EXPECT_TRUE(strength_of(-73) == SignalStrength::Weak);
    EXPECT_TRUE(strength_of(-85) == SignalStrength::Weak);
    EXPECT_TRUE(strength_of(-86) == SignalStrength::VeryWeak);
    EXPECT_TRUE(strength_of(-128) == SignalStrength::VeryWeak);
}

TEST(ble_signal_in_percent_stays_between_0_and_100)
{
    EXPECT_EQ(percent_of(-128), 0);
    EXPECT_EQ(percent_of(-95), 0);
    EXPECT_EQ(percent_of(-94), 1);
    EXPECT_EQ(percent_of(-65), 50);
    EXPECT_EQ(percent_of(-36), 98);
    EXPECT_EQ(percent_of(-35), 100);
    EXPECT_EQ(percent_of(127), 100);
}
#endif
