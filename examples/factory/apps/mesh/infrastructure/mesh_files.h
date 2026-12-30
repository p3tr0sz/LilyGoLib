/**
 * @file  mesh_files.h
 * @brief The files of the app: its settings and its history, on the watch and on the card (hw_config.h).
 */
#pragma once

#include "apps/mesh/application/text_file.h"

namespace mesh {

const TextFile &settings_file();           /* mesh.json */
const TextFile &history_file();         /* mesh-history.txt */

}   // namespace mesh
