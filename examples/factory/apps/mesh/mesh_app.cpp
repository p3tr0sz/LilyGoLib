/**
 * @file  mesh_app.cpp
 * @brief Makes the watch a node of a Meshtastic mesh while it is open: reads and writes the public channel over LoRa, and lists
 *        the nodes nearby.
 *
 * The node is in services/mesh/, because it can go on while this app is closed, and holds the memory and the radio; here is its
 * screen, and its words for that.
 */
#include "application/app_id.h"
#include "core/app/app_code.h"
#include "services/board/board.h"
#include "services/mesh/mesh.h"
#include "ui/screens.h"

#include <lvgl.h>

extern const AppDescription mesh_app;

/* The simulator has a LoRa radio without air (services/lora_radio/sim/). */
#if defined(ARDUINO) && (defined(EXCLUDE_LORA) || !defined(ARDUINO_LILYGO_LORA_SX1262))

static constexpr AppCode CODE = LEFT_OUT;

#else

static AppInstance create(const AppContext &)
{
    mesh::SharedNode &node = mesh::shared_node();
    return mesh::create_mesh_screen({ node.session(), node.new_texts(), mesh::new_text_notice() });
}

LV_IMG_DECLARE(img_radio);
static constexpr AppCode CODE = in_this_build(create, &img_radio, lora_radio_is_there);

#endif

constexpr AppDescription mesh_app = {
    mesh::APP_ID, "Mesh",
    "Read and write messages on a Meshtastic mesh over LoRa.",
    AppCategory::RF, CODE.icon, CODE.create, AppFrame::TitledPage, CODE.is_available, mesh::node_app_resources,
};
