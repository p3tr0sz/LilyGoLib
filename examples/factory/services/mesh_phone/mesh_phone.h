/**
 * @file  mesh_phone.h
 * @brief The link to the official Meshtastic app on a phone, which shows the nodes and messages of this watch and writes through it.
 *        docs/next-step-mesh-phone-pairing.md has the protocol. So far only the simulator has one, over TCP.
 *
 * UI thread only.
 */
#pragma once

#ifndef ARDUINO
/* Every mesh::MeshSession::TICK_MS. Does nothing unless the simulator was started with TWATCH_SIM_MESH_PHONE=<port>, which is 4403 for
 * the app. Only this computer can connect, unless TWATCH_SIM_MESH_PHONE_ANY=1: there is no password. */
void poll_simulated_phone_link();
#endif
