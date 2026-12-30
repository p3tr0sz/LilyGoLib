#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  radio_use_test.cpp
 * @brief What is kept from one opening of the app to the next.
 */
#include "apps/mesh/application/radio_use.h"

#include "tools/host_test.h"

using namespace mesh;

TEST(mesh_radio_use_begins_with_nothing)
{
    RadioUse use = kept_radio_use(KeptValues());
    EXPECT_FALSE(use.has_said_name);
    EXPECT_EQ(use.duty_cycle.used_ms(0), 0u);
}

TEST(mesh_radio_use_comes_back)
{
    KeptValues kept;
    RadioUse use;
    use.has_said_name = true;
    use.said_name_at_ms = 5;
    use.duty_cycle.sent(10, 1234);
    keep_radio_use(kept, use);
    RadioUse again = kept_radio_use(kept);
    EXPECT_TRUE(again.has_said_name);
    EXPECT_EQ(again.said_name_at_ms, 5u);
    EXPECT_EQ(again.duty_cycle.used_ms(20), 1234u);
}
#endif
