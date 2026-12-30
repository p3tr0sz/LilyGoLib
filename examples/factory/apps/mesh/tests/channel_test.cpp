#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  channel_test.cpp
 * @brief The channel of every new node, and the byte that stands for a channel.
 */
#include "apps/mesh/domain/channel.h"

#include "tools/host_test.h"

using namespace mesh;

TEST(mesh_public_channel_has_the_byte_that_other_nodes_expect)
{
    EXPECT_EQ(channel_hash(public_channel()), 0x08);
}

TEST(mesh_channel_hash_uses_the_name_and_only_the_length_of_the_key)
{
    Channel channel = { "", { { 0x12, 0x34 }, 16 } };
    EXPECT_EQ(channel_hash(channel), 0x12 ^ 0x34);
    channel.name = "a";
    EXPECT_EQ(channel_hash(channel), 0x12 ^ 0x34 ^ 'a');
    channel.key.bytes[20] = 0xFF;
    EXPECT_EQ(channel_hash(channel), 0x12 ^ 0x34 ^ 'a');
    channel.key.length = 32;
    EXPECT_EQ(channel_hash(channel), 0x12 ^ 0x34 ^ 'a' ^ 0xFF);
}
#endif
