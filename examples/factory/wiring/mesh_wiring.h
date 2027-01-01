/**
 * @file  mesh_wiring.h
 * @brief Connects the mesh node of this watch (services/mesh/shared_node.h) to the LoRa radio, the sleep of the watch and the
 *        notifications.
 */
#pragma once

void mesh_start();                      /* once, when the shell stands: from now on it listens, if a person wants that */
void mesh_save();                       /* the watch may go off */
bool is_mesh_listening();
bool is_mesh_waiting_for_radio();
bool must_mesh_stay_awake();            /* it listens or has sent the rest in a moment: the watch must not fall asleep before */
