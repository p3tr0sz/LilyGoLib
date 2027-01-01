/**
 * @file  admin_wishes.h
 * @brief What a phone may ask and change: it sets the clock, the names and who is ignored, and reads the settings. Nothing else, such as
 *        the region, a channel, a restart or a reset.
 *
 * What is refused is answered with an error and with the setting as it is, because the app shows a change before it was made.
 */
#pragma once

#include "answers.h"

namespace mesh_phone {

/* How many answers one message has at most. */
inline constexpr size_t MOST_ANSWERS = 3;

void fulfil(uint32_t packet_id, const AdminMessage &wish, mesh::MeshSession &node, PhoneClock &clock, Answers &answers);

}   // namespace mesh_phone
