/**
 * @file  angle_numbers.h
 * @brief Roll, pitch and heading as numbers under their names.
 */
#pragma once

#include "services/motion/motion.h"

#include <lvgl.h>

namespace motion_sensor {

class AngleNumbers {
public:
    struct Fonts {
        const lv_font_t *usual, *on_low_card;
    };

    /* The card has its size already: the numbers get smaller if they would touch its edges. show() must follow, until
     * then there are only stand-ins. */
    void build(lv_obj_t *card, const Fonts &fonts);
    void take_colors_of_theme();
    void show(const MotionSnapshot &now);               /* "--" while there are no angles */
    lv_obj_t *widget() const { return column_; }

private:
    lv_obj_t *add(const char *name);
    void set_font(const lv_font_t *font);

    lv_obj_t *column_ = nullptr;
    lv_obj_t *roll_ = nullptr, *pitch_ = nullptr, *heading_ = nullptr;
};

}   // namespace motion_sensor
