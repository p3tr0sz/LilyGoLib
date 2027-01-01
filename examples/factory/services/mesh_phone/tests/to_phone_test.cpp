#if defined(LIFECYCLE_HOST_TEST)
#include "phone_side.h"

#include <cstring>

using namespace mesh_phone;

static uint8_t s_bytes[LONGEST_MESSAGE];
static const Buffer BUFFER = { s_bytes, sizeof(s_bytes) };
static std::string written(size_t size) { return text_of(s_bytes, size); }

static mesh::Node anna()
{
    mesh::Node node = {};
    node.number = ANNA;
    node.names = { "Anna's node", "ANNA" };
    node.has_said_names = true;
    node.snr_db = -7;
    node.hops = 0;
    return node;
}

TEST(to_phone_my_info_has_the_same_device_id_for_another_number)
{
    const std::string one = written(write_my_info(5000, mesh::TEST_MAC, 3, BUFFER)), other = written(write_my_info(6000, mesh::TEST_MAC, 3, BUFFER));
    EXPECT_EQ(number_in(one, 1), 5000u);
    EXPECT_EQ(number_in(one, 15), 3u);
    EXPECT_EQ(bytes_in(one, 12).size(), size_t{ 16 });
    EXPECT_TRUE(bytes_in(one, 12) == bytes_in(other, 12));
}

TEST(to_phone_node_has_its_names_and_signal)
{
    const std::string node = written(write_node(anna(), NOW_UTC, BUFFER));
    EXPECT_EQ(number_in(node, 1), ANNA);
    EXPECT_TRUE(bytes_in(bytes_in(node, 2), 1) == "!a1b2c3d4");
    EXPECT_TRUE(bytes_in(bytes_in(node, 2), 2) == "Anna's node");
    const uint32_t bits = static_cast<uint32_t>(number_in(node, 4));
    float snr;
    memcpy(&snr, &bits, sizeof(snr));
    EXPECT_TRUE(snr == -7.0f);
    EXPECT_EQ(number_in(node, 5), NOW_UTC);
    EXPECT_TRUE(field_in(node, 9) && number_in(node, 9) == 0);
    EXPECT_FALSE(field_in(node, 11));
}

TEST(to_phone_node_leaves_out_what_nobody_knows)
{
    mesh::Node node = anna();
    node.has_said_names = false;
    node.hops.reset();
    node.is_ignored = true;
    const std::string said = written(write_node(node, 0, BUFFER));
    EXPECT_FALSE(field_in(said, 2));
    EXPECT_FALSE(field_in(said, 5));
    EXPECT_FALSE(field_in(said, 9));
    EXPECT_EQ(number_in(said, 11), 1u);
}

TEST(to_phone_public_channel_looks_as_the_app_knows_it)
{
    const mesh::Channel channel = mesh::public_channel();
    const std::string said = written(write_channel(0, &channel, BUFFER));
    EXPECT_TRUE(bytes_in(bytes_in(said, 2), 2) == "\x01");
    EXPECT_FALSE(field_in(bytes_in(said, 2), 3));
    EXPECT_EQ(number_in(said, 3), 1u);
}

TEST(to_phone_other_channel_has_name_and_key)
{
    mesh::Channel channel = mesh::public_channel();
    channel.name = "Family";
    channel.key.bytes[0] ^= 1;
    const std::string said = written(write_channel(1, &channel, BUFFER));
    EXPECT_TRUE(bytes_in(bytes_in(said, 2), 3) == "Family");
    EXPECT_EQ(bytes_in(bytes_in(said, 2), 2).size(), size_t{ 16 });
    EXPECT_EQ(number_in(said, 3), 2u);
}

TEST(to_phone_free_place_has_no_role)
{
    const std::string said = written(write_channel(3, nullptr, BUFFER));
    EXPECT_EQ(number_in(said, 1), 3u);
    EXPECT_FALSE(field_in(said, 3));
}

TEST(to_phone_longest_text_fits)
{
    const std::string text(239, 'x');
    const std::string packet = written(write_packet({ ANNA, mesh::EVERYBODY, 9, 0, NOW_UTC, { TEXT, text, false, 0 } }, BUFFER));
    EXPECT_TRUE(bytes_in(bytes_in(packet, 4), 2) == text);
    EXPECT_TRUE(write_from_radio(1, Kind::Packet, packet, BUFFER) > 0);
}

TEST(to_phone_says_nothing_when_there_is_no_room)
{
    EXPECT_EQ(write_node(anna(), 0, { s_bytes, 10 }), size_t{ 0 });
    EXPECT_EQ(write_packet({ ANNA, BEN, 9, 0, 0, { TEXT, "Hello there", false, 0 } }, { s_bytes, 10 }), size_t{ 0 });
}

#endif
