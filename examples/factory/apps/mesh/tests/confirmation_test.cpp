#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  confirmation_test.cpp
 * @brief Who gets a confirmation, what it says, and how far it goes.
 */
#include "apps/mesh/domain/confirmation.h"

#include "hex.h"
#include "tools/host_test.h"

using namespace mesh;

static constexpr NodeNumber OWN = 0x11223344;

static ChannelPacket packet_with(uint8_t hop_start, uint8_t hop_limit)
{
    ChannelPacket packet = {};
    packet.header.to = OWN;
    packet.header.wants_ack = true;
    packet.header.hop_start = hop_start;
    packet.header.hop_limit = hop_limit;
    return packet;
}

TEST(mesh_only_a_packet_to_this_watch_that_wants_it_is_confirmed)
{
    ChannelPacket packet = packet_with(3, 3);
    EXPECT_TRUE(wants_confirmation(packet, OWN));
    packet.header.to = EVERYBODY;
    EXPECT_FALSE(wants_confirmation(packet, OWN));
    packet.header.to = OWN + 1;
    EXPECT_FALSE(wants_confirmation(packet, OWN));
    packet.header.to = OWN;
    packet.header.wants_ack = false;
    EXPECT_FALSE(wants_confirmation(packet, OWN));
}

TEST(mesh_confirmation_says_no_error_and_which_packet)
{
    std::vector<uint8_t> bytes(LONGEST_PAYLOAD);
    bytes.resize(write_data(confirmation_of(0x3d404a87), bytes.data(), bytes.size()));
    EXPECT_TRUE(bytes == bytes_of("08051202180035874a403d4800"));
}

TEST(mesh_confirmation_goes_a_little_further_than_the_packet_came)
{
    EXPECT_EQ(hops_back(packet_with(7, 7), 3), 2);
    EXPECT_EQ(hops_back(packet_with(7, 6), 3), 3);
    EXPECT_EQ(hops_back(packet_with(7, 4), 3), 3);
    EXPECT_EQ(hops_back(packet_with(7, 2), 3), 5);
    EXPECT_EQ(hops_back(packet_with(0, 0), 3), 3);          /* old firmware, nobody knows */
    ChannelPacket packet = packet_with(0, 0);
    packet.data.has_permissions = true;
    EXPECT_EQ(hops_back(packet, 3), 0);
    packet = packet_with(7, 5);
    packet.data.answer_to = 1;
    EXPECT_EQ(hops_back(packet, 3), 0);
}
#endif
