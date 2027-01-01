#include "mesh.h"

namespace mesh {

static bool open_node(const app_resource_t *, resource_error_t *error)
{
    return shared_node().open_for_app(error);
}

static void app_has_closed(const app_resource_t *)
{
    shared_node().app_has_closed();
}

static constexpr app_resource_t NODE = { "LoRa radio", open_node, app_has_closed, nullptr };

const app_resource_t *const node_app_resources[] = { &NODE, nullptr };

}   // namespace mesh
