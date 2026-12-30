#if defined(LIFECYCLE_HOST_TEST) && !defined(LVGL_HOST_TEST)
/* What mesh_app.cpp links to, empty: the tests read its description and never open it. The real ones need LVGL and the
 * hardware layer. */
#include "apps/mesh/application/mesh_session.h"
#include "core/app/app_instance.h"
#include "services/board/board.h"

#include <stdlib.h>

bool lora_radio_is_there()
{
    return board_has_lora_radio();
}

namespace mesh {

MeshParts this_watch(const AppMemory &)
{
    abort();
}

AppInstance create_mesh_screen(const MeshParts &)
{
    return {};
}

}   // namespace mesh
#endif
