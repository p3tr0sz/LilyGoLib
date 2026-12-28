#include "change_toast.h"

#include "apps/alarm/domain/time_words.h"
#include "ui_kit/toast.h"

#include <lvgl.h>

namespace alarms {

void say(const Change &change, const char *otherwise)
{
    RingsInText rings_in;
    const char *first = otherwise;
    if (!change.is_saved) {
        first = "The change was not saved";
    } else if (change.rings_in_s) {
        write_rings_in(*change.rings_in_s, rings_in);
        first = rings_in;
    }
    const char *const second = change.ended_snooze ? "Snooze cancelled" : "";
    if (!first[0] && !second[0]) return;
    char text[64];
    lv_snprintf(text, sizeof(text), "%s%s%s", first, first[0] && second[0] ? "\n" : "", second);
    ui_toast(text);
}

}   // namespace alarms
