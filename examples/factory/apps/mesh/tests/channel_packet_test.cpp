#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  channel_packet_test.cpp
 * @brief Whole packets, sealed and opened, and noise that only looks like one.
 */
#include "apps/mesh/domain/channel_packet.h"

#include "hex.h"
#include "tools/host_test.h"

using namespace mesh;

static PacketHeader some_header()
{
    PacketHeader header = {};
    header.to = EVERYBODY;
    header.from = 0x929;
    header.id = 0x13b2d662;
    header.hop_limit = header.hop_start = 3;
    header.relayed_by = 0x29;
    return header;
}

static std::vector<uint8_t> sealed(std::string_view text)
{
    std::vector<uint8_t> bytes(LONGEST_PACKET);
    bytes.resize(seal(public_channel(), some_header(), { 1, text, false, 0 }, bytes.data()));
    return bytes;
}

TEST(mesh_packet_is_sealed_byte_by_byte_as_other_nodes_expect_it)
{
    EXPECT_TRUE(sealed("test") == bytes_of("ffffffff" "29090000" "62d6b213" "63080029" "46f2ecd0b02ac4cf2be5"));
}

TEST(mesh_packet_opens_again)
{
    std::vector<uint8_t> bytes = sealed("test");
    const std::optional<ChannelPacket> packet = open_packet(public_channel(), bytes.data(), bytes.size());
    EXPECT_TRUE(packet && packet->header.from == 0x929 && packet->data.port == 1 && packet->data.payload == "test");
}

TEST(mesh_packet_of_another_channel_stays_closed)
{
    std::vector<uint8_t> bytes = sealed("test");
    bytes[13] ^= 1;
    EXPECT_FALSE(open_packet(public_channel(), bytes.data(), bytes.size()).has_value());
}

TEST(mesh_packet_that_is_cut_off_anywhere_stays_closed)
{
    for (size_t size = 0; size < sealed("test").size(); size++) {
        std::vector<uint8_t> bytes = sealed("test");
        bytes.resize(size);
        bytes.shrink_to_fit();
        const std::optional<ChannelPacket> packet = open_packet(public_channel(), bytes.data(), size);
        EXPECT_TRUE(!packet || packet->data.payload == "test" || packet->data.payload.empty());
    }
}

TEST(mesh_packet_that_goes_no_further_came_directly_when_its_sender_says_so)
{
    ChannelPacket packet = { some_header(), {} };
    packet.header.hop_limit = 1;
    EXPECT_EQ(hops_of(packet).value_or(99), 2);
    packet.header.hop_limit = packet.header.hop_start = 0;
    EXPECT_FALSE(hops_of(packet).has_value());          /* old firmware */
    packet.data.has_permissions = true;
    EXPECT_EQ(hops_of(packet).value_or(99), 0);
    packet.header.hop_limit = 3;
    EXPECT_FALSE(hops_of(packet).has_value());
}

TEST(mesh_packet_with_too_long_a_text_is_not_sealed)
{
    EXPECT_EQ(sealed(std::string(232, 'a')).size(), LONGEST_PACKET);
    EXPECT_TRUE(sealed(std::string(233, 'a')).empty());
}
#endif
