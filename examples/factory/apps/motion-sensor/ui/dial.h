/**
 * @file  dial.h
 * @brief A round dial with a ball on it that rolls to the lower side.
 */
#pragma once

#include <lvgl.h>

namespace motion_sensor {

class Dial {
public:
    void build(lv_obj_t *parent);
    void show(float roll, float pitch);
    void take_colors_of_theme();

    lv_obj_t *widget() const { return ring_; }

private:
    lv_obj_t *ring_ = nullptr;
    lv_obj_t *ball_ = nullptr;
};

}   // namespace motion_sensor
