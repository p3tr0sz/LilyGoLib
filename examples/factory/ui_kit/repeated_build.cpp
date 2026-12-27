#include "repeated_build.h"

bool RepeatedBuild::try_on(lv_obj_t *parent, const UiBuild &build, size_t room)
{
    const bool is_built = ui_build_or_undo(parent, build, room);
    if (!is_built && !was_refused_) ui_say_no_memory();
    was_refused_ = !is_built;
    return is_built;
}
