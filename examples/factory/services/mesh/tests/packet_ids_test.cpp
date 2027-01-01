#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  packet_ids_test.cpp
 * @brief Numbers of packets.
 */
#include "services/mesh/packet_ids.h"

#include "tools/host_test.h"

#include <set>

using namespace mesh;

TEST(mesh_packet_ids_differ_even_when_chance_gives_the_same)
{
    for (const uint32_t random : { 0u, 1234567u, 0xFFFFFFFFu }) {
        PacketIds ids;
        std::set<uint32_t> given;
        for (int i = 0; i < 1000; i++) given.insert(ids.next(random));
        EXPECT_EQ(given.size(), 1000u);
        EXPECT_EQ(given.count(0), 0u);
    }
}

TEST(mesh_packet_ids_leave_out_what_somebody_else_has_used)
{
    PacketIds ids;
    const uint32_t first = ids.next(5 << 10);
    EXPECT_TRUE(ids.is_used(first) && ids.is_used(0) && !ids.is_used(first + 1));
    ids.use(first + 1);
    EXPECT_TRUE(ids.is_used(first + 1));
    EXPECT_EQ(ids.next(5 << 10), first + 2);
}

TEST(mesh_packet_ids_forget_the_oldest)
{
    PacketIds ids;
    for (uint32_t id = 1; id <= PacketIds::MOST; id++) ids.use(id);
    EXPECT_TRUE(ids.is_used(1));
    ids.use(1000);
    EXPECT_FALSE(ids.is_used(1));
    EXPECT_TRUE(ids.is_used(2) && ids.is_used(1000));
}

TEST(mesh_packet_ids_begin_somewhere_else_after_a_restart)
{
    EXPECT_TRUE(PacketIds().next(5 << 10) != PacketIds().next(6 << 10));
}
#endif
