/**
 * @file  test_picture.h
 * @brief The pattern that fills the screen, and what a finger or a key does on it. It is drawn straight from the list of its
 *        rectangles: no widget for each of them, and no buffer for a picture.
 */
#pragma once

#include "picture_controls.h"

#include <lvgl.h>

namespace display_test {

class TestPicture {
public:
    explicit TestPicture(PictureControls &controls) : controls_(controls) {}

    void build(lv_obj_t *root);             /* with the first pattern, and in no group */
    void step(int steps);
    void write_name(lv_obj_t *label) const; /* "03/13  Red" */

    /* The keys and the encoder act on the picture from now on, until it is taken out of the group. */
    void take_keys(lv_group_t *group);
    void give_up_keys();

private:
    static void draw_cb(lv_event_t *event);
    static void input_cb(lv_event_t *event);
    void draw(lv_layer_t *layer) const;
    void pressed(uint32_t key);

    PictureControls &controls_;
    lv_obj_t *widget_ = nullptr;
    int pattern_ = 0;
};

}   // namespace display_test
