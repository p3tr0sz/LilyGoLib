#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  node_for_apps_test.cpp
 * @brief What an app declares to have the node. What that does is in shared_node_test.cpp.
 */
#include "services/mesh/mesh.h"

#include "tools/host_test.h"

using namespace mesh;

TEST(mesh_app_declares_the_node_under_the_name_of_the_radio)
{
    EXPECT_TRUE(node_app_resources[0] && !node_app_resources[1]);
    EXPECT_STREQ(node_app_resources[0]->name, "LoRa radio");
    EXPECT_TRUE(node_app_resources[0]->acquire && node_app_resources[0]->release);
}
#endif
