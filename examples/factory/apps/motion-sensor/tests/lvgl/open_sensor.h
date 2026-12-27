/**
 * @file  open_sensor.h
 * @brief The opened screen of the app, with a sensor that the test moves.
 */
#pragma once

#include "apps/motion-sensor/ui/dial_screen.h"
#include "ui_kit/tests/lvgl/app_on_page.h"

#include <new>

/* The sensor of the watch. It outlives the screens. */
class TestSensor final : public MotionSensor {
public:
    MotionSnapshot read() override
    {
        reads++;
        if (has_no_memory) throw std::bad_alloc();      /* ends build() half-way: all widgets, but no timer */
        return shown;
    }
    bool is_on() const override { return users > 0 && answers; }
    void add_user() override { users++; }
    void remove_user() override { users--; }

    void hold(float roll, float pitch, float heading)
    {
        shown.is_valid = true;
        shown.roll = roll;
        shown.pitch = pitch;
        shown.heading = heading;
    }

    MotionSnapshot shown;
    bool answers = true, has_no_memory = false;
    int users = 0, reads = 0;
};

inline TestSensor s_sensor;

class OpenSensor : public AppOnPage {
public:
    OpenSensor()
    {
        s_sensor.shown = {};
        s_sensor.answers = true;
        AppInstance made = motion_sensor::create_dial_screen(s_sensor);
        theme = made.theme;
        power = made.power;
        open(std::move(made.screen));
    }

    lv_obj_t *dial() { return part(&lv_arc_class); }
    lv_obj_t *ball() { return lv_obj_get_child(dial(), 0); }
    lv_obj_t *message() { return find_text(page(), "The motion sensor does not answer."); }
    bool shows(const char *text) { return is_seen(find_text(page(), text)); }
    static bool is_seen(lv_obj_t *widget) { return widget && lv_obj_is_visible(widget); }

    /* The label under its name. */
    std::string number(const char *name)
    {
        lv_obj_t *caption = find_text(page(), name);
        return lv_label_get_text(lv_obj_get_sibling(caption, 1));
    }

    /* From the middle of the dial to that of the ball. */
    lv_point_t ball_place()
    {
        lv_area_t outer, inner;
        lv_obj_update_layout(page());
        lv_obj_get_coords(dial(), &outer);
        lv_obj_get_coords(ball(), &inner);
        return { (inner.x1 + inner.x2 - outer.x1 - outer.x2) / 2, (inner.y1 + inner.y2 - outer.y1 - outer.y2) / 2 };
    }

    void hold(float roll, float pitch, float heading)
    {
        s_sensor.hold(roll, pitch, heading);
        run(150);
    }

    ThemeListener *theme;
    PowerListener *power;
};
