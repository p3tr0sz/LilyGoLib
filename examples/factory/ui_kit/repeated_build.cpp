#include "repeated_build.h"

#include "core/memory/memory_room.h"

/* The question before ui_try_build() asks it, because that one tells the person each time. */
bool RepeatedBuild::try_on(lv_obj_t *parent, const UiBuild &build, size_t room)
{
    if (was_refused_ && !memory_has_room_for(HeapToAsk::kPsram, room)) return false;
    was_refused_ = !ui_try_build(parent, build, room);
    return !was_refused_;
}
