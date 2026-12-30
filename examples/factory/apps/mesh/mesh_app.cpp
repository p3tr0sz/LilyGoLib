/**
 * @file  mesh_app.cpp
 * @brief Makes the watch a node of a Meshtastic mesh while it is open: reads and writes the public channel over LoRa, and lists
 *        the nodes nearby.
 *
 * domain/ knows how nodes talk, application/ is one of them, ui/ shows what it hears. docs/mesh-roadmap.md has the protocol and
 * what is still to come.
 */
#include "application/app_id.h"
#include "core/app/app_code.h"
#include "core/lifecycle/watch_parts.h"
#include "infrastructure/this_watch.h"
#include "services/board/board.h"
#include "ui/screens.h"

#include <lvgl.h>

extern const AppDescription mesh_app;

/* The simulator has a LoRa radio without air (services/lora_radio/sim/). */
#if defined(ARDUINO) && (defined(EXCLUDE_LORA) || !defined(ARDUINO_LILYGO_LORA_SX1262))

static constexpr AppCode CODE = LEFT_OUT;

#else

static AppInstance create(const AppContext &context)
{
    return mesh::create_mesh_screen(mesh::this_watch(context.memory));
}

LV_IMG_DECLARE(img_radio);
static constexpr AppCode CODE = in_this_build(create, &img_radio, lora_radio_is_there);

#endif

static constexpr auto BUFFERS = declared_buffers(mesh::NODES, mesh::MESSAGES);

constexpr AppDescription mesh_app = {
    mesh::APP_ID, "Mesh",
    "Read and write messages on a Meshtastic mesh over LoRa.",
    AppCategory::RF, CODE.icon, CODE.create, AppFrame::TitledPage, CODE.is_available, lora_app_resources,
    BUFFERS.data(), BUFFERS.size(),
};
