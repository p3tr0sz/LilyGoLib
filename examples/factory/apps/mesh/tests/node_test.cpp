#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  node_test.cpp
 * @brief Numbers and names of nodes.
 */
#include "apps/mesh/domain/node.h"

#include "apps/mesh/domain/packet_header.h"
#include "tools/host_test.h"

#include <string>

using namespace mesh;

static constexpr MacAddress MAC = { 0x8c, 0xbf, 0xea, 0x01, 0x02, 0x03 };

TEST(mesh_node_number_is_the_same_every_time_and_not_the_one_meshtastic_makes)
{
    EXPECT_EQ(node_number(MAC), 0x88644355u);
    EXPECT_TRUE(node_number(MAC) != 0xea010203);
    MacAddress other = MAC;
    other[5]++;
    EXPECT_EQ(node_number(other), 0x81643850u);
}

TEST(mesh_relay_byte_is_never_0)
{
    EXPECT_EQ(relay_byte(0x12345678), 0x78);
    EXPECT_EQ(relay_byte(0x12345600), 0xFF);
}

TEST(mesh_node_id_has_all_eight_digits)
{
    NodeIdText id;
    write_node_id(0x0000abcd, id);
    EXPECT_STREQ(id, "!0000abcd");
}

TEST(mesh_names_nobody_gave_are_made_of_the_number)
{
    const NodeNames other = names_by_number(0x1234000f), own = names_from("", "  ", 0x1234000f);
    EXPECT_STREQ(other.long_name, "Node 000f");
    EXPECT_STREQ(other.short_name, "000f");
    EXPECT_STREQ(own.long_name, "Watch 000f");
    EXPECT_STREQ(own.short_name, "000f");
}

TEST(mesh_names_are_cut_to_what_other_nodes_keep)
{
    const NodeNames names = names_from("123456789012345678901234567890", "😀x", 1);
    EXPECT_EQ(std::string(names.long_name), "123456789012345678901234");
    EXPECT_STREQ(names.short_name, "😀");
}
#endif
