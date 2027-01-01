#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  node_for_apps_test.cpp
 * @brief An app that declares the node has it until it gives its resources back. The rest is in shared_node_app_test.cpp.
 */
#include "fake_shared_node.h"
#include "watch_with_node.h"

using namespace mesh;

TEST(mesh_app_has_the_node_as_long_as_it_holds_what_it_declares)
{
    Watch watch("");
    s_shared_node = &watch.node;
    const app_resource_t *const node = node_app_resources[0];
    EXPECT_TRUE(node_app_resources[1] == nullptr);
    EXPECT_STREQ(node->name, "LoRa radio");
    EXPECT_TRUE(node->acquire(node, &watch.error));
    EXPECT_TRUE(watch.radio.is_held_by_app() && watch.mesh.radio.is_on);
    node->release(node);
    EXPECT_FALSE(watch.radio.is_held_by_app() || watch.mesh.radio.is_on);
    watch.other.take(&watch.error);
    EXPECT_FALSE(node->acquire(node, &watch.error));
    EXPECT_STREQ(watch.error.message, "LoRa radio is in use by somebody else.");
    s_shared_node = nullptr;
}
#endif
