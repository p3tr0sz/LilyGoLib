/**
 * @file  mesh.h
 * @brief This watch as a node of a Meshtastic mesh, over its LoRa radio: with a person in the app Mesh, or by itself while that is
 *        closed. docs/mesh-roadmap.md has the protocol and what is still to come.
 *
 * Whoever makes a MeshSession owns lora_radio_part (core/lifecycle/watch_parts.h) as long as it lives. UI thread only.
 */
#pragma once

#include "mesh_session.h"
#include "readable_text.h"

namespace mesh {

/* This board has a radio for it, and its functions are in this build. */
bool can_be_a_node();

/* What a node gets from this watch. `new_texts` is nullptr. */
MeshParts this_watch(const AppMemory &memory);

/* The one that lights the display. For a person who does not look. */
NewTexts &new_text_notice();

}   // namespace mesh
