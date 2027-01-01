/**
 * @file  mesh.h
 * @brief This watch as a node of a Meshtastic mesh, over its LoRa radio: with a person in the app Mesh, or by itself while that is
 *        closed. docs/mesh-roadmap.md has the protocol and what is still to come.
 *
 * There is one node, shared_node(), and only that one makes a MeshSession. UI thread only.
 */
#pragma once

#include "node_info.h"
#include "protobuf.h"
#include "readable_text.h"
#include "shared_node.h"

namespace mesh {

/* This board has a radio for it, and its functions are in this build. */
bool can_be_a_node();

/* What a node gets from this watch. `new_texts` is nullptr. */
MeshParts this_watch(const AppMemory &memory);

SharedNode &shared_node();

/* For AppDescription::resources: shared_node().session() is there as long as the app is open. */
extern const app_resource_t *const node_app_resources[];

/* The one that lights the display. For a person who does not look. */
Notice &new_text_notice();

}   // namespace mesh
