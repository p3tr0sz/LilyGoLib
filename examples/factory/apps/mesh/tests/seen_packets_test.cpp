#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  seen_packets_test.cpp
 * @brief The same packet twice.
 */
#include "apps/mesh/domain/seen_packets.h"

#include "tools/host_test.h"

using namespace mesh;

TEST(mesh_packet_is_new_only_once)
{
    SeenPackets seen;
    EXPECT_TRUE(seen.is_new(1, 0));
    EXPECT_FALSE(seen.is_new(1, 0));
    EXPECT_TRUE(seen.is_new(2, 0));
    EXPECT_TRUE(seen.is_new(1, 1));
}

TEST(mesh_oldest_packet_is_forgotten_first)
{
    SeenPackets seen;
    for (uint32_t id = 0; id <= SeenPackets::MOST; id++) EXPECT_TRUE(seen.is_new(1, id));
    EXPECT_FALSE(seen.is_new(1, 1));
    EXPECT_TRUE(seen.is_new(1, 0));
}
#endif
