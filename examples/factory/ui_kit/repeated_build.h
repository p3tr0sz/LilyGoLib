/**
 * @file  repeated_build.h
 * @brief ui_try_build() for what is drawn again every few seconds, such as a list of what is nearby: a person hears once
 *        that there is no memory, not every time.
 */
#pragma once

#include "try_build.h"

class RepeatedBuild {
public:
    /* As ui_try_build(). false: `parent` is as before. The person is told then, but not again until it has worked. */
    bool try_on(lv_obj_t *parent, const UiBuild &build, size_t room = UI_ROOM_FOR_PART);

private:
    bool was_refused_ = false;
};
