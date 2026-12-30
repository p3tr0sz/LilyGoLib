#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  packet_header_test.cpp
 * @brief The 16 bytes in front of a packet, with a packet that the Meshtastic firmware uses in its own tests.
 */
#include "apps/mesh/domain/packet_header.h"

#include "hex.h"
#include "tools/host_test.h"

using namespace mesh;

TEST(mesh_header_of_a_known_packet_is_read)
{
    const std::vector<uint8_t> bytes = bytes_of("8c646d7a2909000062d6b2136b000000");
    const std::optional<PacketHeader> header = read_header(bytes.data(), bytes.size());
    EXPECT_TRUE(header.has_value());
    if (!header) return;
    EXPECT_EQ(header->to, 0x7a6d648cu);
    EXPECT_EQ(header->from, 0x929u);
    EXPECT_EQ(header->id, 0x13b2d662u);
    EXPECT_EQ(header->hop_limit, 3);
    EXPECT_EQ(header->hop_start, 3);
    EXPECT_TRUE(header->wants_ack);
    EXPECT_FALSE(header->came_over_internet);
}

TEST(mesh_header_is_written_as_it_was_read)
{
    for (const char *hex : { "8c646d7a2909000062d6b2136b000000", "ffffffff0403020104030201f7081234", "0100000002000000030000001200ff01" }) {
        const std::vector<uint8_t> bytes = bytes_of(hex);
        std::vector<uint8_t> written(HEADER_SIZE);
        write_header(*read_header(bytes.data(), bytes.size()), written.data());
        EXPECT_TRUE(written == bytes);
    }
}

TEST(mesh_header_of_a_packet_that_cannot_be_is_refused)
{
    std::vector<uint8_t> bytes = bytes_of("8c646d7a2909000062d6b2136b0000");
    EXPECT_FALSE(read_header(bytes.data(), bytes.size()).has_value());
    EXPECT_FALSE(read_header(nullptr, 0).has_value());
    for (const char *hex : { "8c646d7a0000000062d6b2136b000000", "8c646d7affffffff62d6b2136b000000" }) {
        bytes = bytes_of(hex);
        EXPECT_FALSE(read_header(bytes.data(), bytes.size()).has_value());
    }
}

TEST(mesh_hops_are_known_only_when_the_header_makes_sense)
{
    PacketHeader header = {};
    EXPECT_FALSE(hops_taken(header).has_value());
    header.hop_start = 3;
    header.hop_limit = 3;
    EXPECT_EQ(hops_taken(header).value_or(99), 0);
    header.hop_limit = 0;
    EXPECT_EQ(hops_taken(header).value_or(99), 3);
    header.hop_limit = 4;
    EXPECT_FALSE(hops_taken(header).has_value());
}
#endif
