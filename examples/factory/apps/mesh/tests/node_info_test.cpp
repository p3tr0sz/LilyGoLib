#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  node_info_test.cpp
 * @brief What nodes say about themselves.
 */
#include "apps/mesh/domain/node_info.h"

#include "hex.h"
#include "tools/host_test.h"

using namespace mesh;

TEST(mesh_own_node_info_is_written_field_by_field)
{
    std::vector<uint8_t> buffer(100);
    buffer.resize(write_own_node_info(0xa1b2c3d4, names_from("Anna", "AN", 1), buffer.data(), buffer.size()));
    EXPECT_TRUE(buffer == bytes_of("0a09" "216131623263336434" "1204" "416e6e61" "1a02" "414e" "2872" "3801" "4801"));
}

TEST(mesh_longest_own_node_info_fits_into_a_hundred_bytes)
{
    uint8_t buffer[100];
    const NodeNames names = names_from("123456789012345678901234", "1234", 1);
    EXPECT_TRUE(write_own_node_info(0xFFFFFFF0, names, buffer, sizeof(buffer)) > 0);
    EXPECT_EQ(write_own_node_info(0xFFFFFFF0, names, buffer, 20), 0u);
}

TEST(mesh_node_info_of_another_node_gives_its_names)
{
    const std::vector<uint8_t> bytes = bytes_of("1204" "416e6e61" "1a02" "414e" "2203010203" "9a060101");
    const std::optional<NodeNames> names = read_node_info(view_of(bytes), 1);
    EXPECT_TRUE(names && *names == names_from("Anna", "AN", 1));
}

TEST(mesh_node_info_without_names_gets_some)
{
    const std::optional<NodeNames> names = read_node_info("", 0xabcd);
    EXPECT_TRUE(names && *names == names_by_number(0xabcd));
}

TEST(mesh_node_info_that_is_cut_off_is_refused)
{
    EXPECT_FALSE(read_node_info("\x12\x04" "Ann", 1).has_value());
}
#endif
