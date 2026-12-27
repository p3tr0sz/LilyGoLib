#include "try_build.h"

#include "core/memory/memory_room.h"
#include "toast.h"

void ui_say_no_memory() { ui_toast("Not enough memory"); }

static void remove_children_after(lv_obj_t *parent, uint32_t count)
{
    while (lv_obj_get_child_count(parent) > count) lv_obj_delete(lv_obj_get_child(parent, -1));
}

bool ui_build_or_undo(lv_obj_t *parent, const UiBuild &build, size_t room)
{
    const uint32_t before = lv_obj_get_child_count(parent);
    if (memory_has_room_for(HeapToAsk::kPsram, room)) {
        try {
            build(parent);
            return true;
        } catch (...) {
            remove_children_after(parent, before);
        }
    }
    return false;
}

bool ui_try_build(lv_obj_t *parent, const UiBuild &build, size_t room)
{
    if (ui_build_or_undo(parent, build, room)) return true;
    ui_say_no_memory();
    return false;
}
