/**
 * @file      ui_sensor.cpp
 * @author    Lewis He (lewishe@outlook.com)
 * @license   MIT
 * @copyright Copyright (c) 2025  ShenZhen XinYuan Electronic Technology Co., Ltd
 * @date      2025-01-05
 *
 */
#include "ui_define.h"

/* Sensor on boards with a BMA423, which measures no rotation: steps, gestures and acceleration. The other boards have
 * apps/motion-sensor/. */
#if FACTORY_HAS_BMA423 && !FACTORY_HAS_BHI260 && !defined(EXCLUDE_IMU)

typedef struct {
    lv_obj_t *steps;
    lv_obj_t *activity;
    lv_obj_t *orientation;
    lv_obj_t *step_events;
    lv_obj_t *last_event;
    lv_obj_t *tap_events;
    lv_obj_t *motion_events;
    lv_obj_t *accel_xyz;
    lv_obj_t *g_force;
    lv_obj_t *peak_g;
} bma_label_t;

static bma_label_t label_bma;
static lv_obj_t *page_container = NULL;
static lv_timer_t *timer = NULL;
static lv_obj_t *quit_btn = NULL;
static lv_obj_t *bma_orientation_led = NULL;

static lv_obj_t *card_value_label(lv_obj_t *row)
{
    if (!row) return NULL;
    uint32_t child_count = lv_obj_get_child_count(row);
    if (child_count == 0) return NULL;
    return lv_obj_get_child(row, child_count - 1);
}

static const char *bma_activity_text(bma_activity_t activity)
{
    switch (activity) {
    case BMA_ACTIVITY_STATIONARY:
        return "Still";
    case BMA_ACTIVITY_WALKING:
        return "Walking";
    case BMA_ACTIVITY_RUNNING:
        return "Running";
    default:
        return "Unknown";
    }
}

static const char *bma_event_text(bma_sensor_event_t event)
{
    switch (event) {
    case BMA_SENSOR_EVENT_STEP:
        return "Step";
    case BMA_SENSOR_EVENT_SINGLE_TAP:
        return "Single Tap";
    case BMA_SENSOR_EVENT_DOUBLE_TAP:
        return "Double Tap";
    case BMA_SENSOR_EVENT_TRIPLE_TAP:
        return "Triple Tap";
    case BMA_SENSOR_EVENT_ACTIVITY:
        return "Activity";
    case BMA_SENSOR_EVENT_TILT:
        return "Tilt";
    case BMA_SENSOR_EVENT_ANY_MOTION:
        return "Motion";
    case BMA_SENSOR_EVENT_NO_MOTION:
        return "No Motion";
    case BMA_SENSOR_EVENT_DATA_READY:
        return "Data Ready";
    default:
        return "--";
    }
}

static const char *bma_orientation_text(uint8_t orientation, uint8_t reverse)
{
    if (reverse) return "Face Down";
    switch (orientation) {
    case LV_ALIGN_TOP_LEFT:
        return "Top Left";
    case LV_ALIGN_TOP_RIGHT:
        return "Top Right";
    case LV_ALIGN_BOTTOM_LEFT:
        return "Bottom Left";
    case LV_ALIGN_BOTTOM_RIGHT:
        return "Bottom Right";
    case LV_ALIGN_CENTER:
        return "Face Up";
    default:
        return "--";
    }
}

static void bma_reset_cb(lv_event_t *e)
{
    hw_feedback();
    hw_reset_bma_sensor_stats();
}

static void bma_update_timer_cb(lv_timer_t *t)
{
    bma_sensor_snapshot_t snapshot;
    hw_get_bma_sensor_snapshot(snapshot);
    if (!snapshot.valid) return;

    char buf[64];
    if (label_bma.steps) {
        lv_label_set_text_fmt(label_bma.steps, "%lu", (unsigned long)snapshot.step_count);
    }
    if (label_bma.activity) {
        lv_label_set_text(label_bma.activity, bma_activity_text(snapshot.activity));
    }
    if (label_bma.orientation) {
        lv_label_set_text(label_bma.orientation,
                          bma_orientation_text(snapshot.orientation, snapshot.reverse));
    }
    if (label_bma.step_events) {
        lv_label_set_text_fmt(label_bma.step_events, "%lu", (unsigned long)snapshot.step_events);
    }
    if (label_bma.last_event) {
        lv_label_set_text(label_bma.last_event, bma_event_text(snapshot.last_event));
    }
    if (label_bma.tap_events) {
        snprintf(buf, sizeof(buf), "S %lu  D %lu",
                 (unsigned long)snapshot.single_taps,
                 (unsigned long)snapshot.double_taps);
        lv_label_set_text(label_bma.tap_events, buf);
    }
    if (label_bma.motion_events) {
        snprintf(buf, sizeof(buf), "Move %lu  Tilt %lu",
                 (unsigned long)snapshot.motion_events,
                 (unsigned long)snapshot.tilt_events);
        lv_label_set_text(label_bma.motion_events, buf);
    }
    if (label_bma.accel_xyz) {
        if (snapshot.accel_valid) {
            snprintf(buf, sizeof(buf), "%.1f %.1f %.1f",
                     snapshot.accel_x, snapshot.accel_y, snapshot.accel_z);
            lv_label_set_text(label_bma.accel_xyz, buf);
        } else {
            lv_label_set_text(label_bma.accel_xyz, "--");
        }
    }
    if (label_bma.g_force) {
        snprintf(buf, sizeof(buf), "%.2fg", snapshot.magnitude / 9.80665f);
        lv_label_set_text(label_bma.g_force, buf);
    }
    if (label_bma.peak_g) {
        snprintf(buf, sizeof(buf), "%.2fg", snapshot.peak_magnitude / 9.80665f);
        lv_label_set_text(label_bma.peak_g, buf);
    }

    if (bma_orientation_led) {
        lv_obj_align(bma_orientation_led,
                     snapshot.accel_valid ? static_cast<lv_align_t>(snapshot.orientation) : LV_ALIGN_CENTER,
                     0, 0);
        lv_led_set_color(bma_orientation_led,
                         snapshot.reverse ? lv_palette_main(LV_PALETTE_RED) : lv_palette_main(LV_PALETTE_GREEN));
    }
}

static void back_event_handler(lv_event_t *e)
{
    hw_unregister_imu_process();

    if (timer) {
        lv_timer_del(timer); timer = NULL;
    }
    if (page_container) {
        ui_destroy_app_page(page_container);
        page_container = NULL;
    }

    if (quit_btn) {
        lv_obj_del_async(quit_btn);
        quit_btn = NULL;
    }
    memset(&label_bma, 0, sizeof(label_bma));
    bma_orientation_led = NULL;

    menu_show();
}

void ui_sensor_enter(lv_obj_t *parent)
{
    hw_register_imu_process();

    page_container = ui_create_main_page(parent, back_event_handler);

    memset(&label_bma, 0, sizeof(label_bma));
    bma_orientation_led = NULL;
    bool small = is_screen_small();

    lv_obj_t *card = ui_create_card(page_container, "Orientation");
    lv_obj_t *cont = lv_obj_create(card);
    lv_obj_set_size(cont, small ? 72 : 120, small ? 72 : 120);
    lv_obj_set_style_bg_opa(cont, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(cont, 1, 0);
    lv_obj_set_style_border_color(cont, UI_COLOR_DIVIDER, 0);
    lv_obj_set_style_radius(cont, 8, 0);
    lv_obj_remove_flag(cont, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_center(cont);

    bma_orientation_led = lv_led_create(cont);
    lv_led_set_brightness(bma_orientation_led, 150);
    lv_led_set_color(bma_orientation_led, lv_palette_main(LV_PALETTE_GREEN));
    lv_obj_align(bma_orientation_led, LV_ALIGN_CENTER, 0, 0);

    lv_obj_t *info_row = ui_create_card_info(card, LV_SYMBOL_REFRESH, "Position", "--");
    label_bma.orientation = card_value_label(info_row);

    card = ui_create_card(page_container, "Motion");
    info_row = ui_create_card_info(card, LV_SYMBOL_LIST, "Steps", "0");
    label_bma.steps = card_value_label(info_row);
    info_row = ui_create_card_info(card, LV_SYMBOL_REFRESH, "Activity", "Unknown");
    label_bma.activity = card_value_label(info_row);
    info_row = ui_create_card_info(card, LV_SYMBOL_REFRESH, "Step Events", "0");
    label_bma.step_events = card_value_label(info_row);
    ui_create_card_button(card, LV_SYMBOL_REFRESH, "Counters",
                          FACTORY_WATCH_UI ? "Reset counters" : "Reset", bma_reset_cb);

    card = ui_create_card(page_container, "Gesture");
    info_row = ui_create_card_info(card, LV_SYMBOL_SETTINGS, "Last", "--");
    label_bma.last_event = card_value_label(info_row);
    info_row = ui_create_card_info(card, LV_SYMBOL_REFRESH, "Taps", "S 0  D 0");
    label_bma.tap_events = card_value_label(info_row);
    info_row = ui_create_card_info(card, LV_SYMBOL_REFRESH, "Motion", "Move 0  Tilt 0");
    label_bma.motion_events = card_value_label(info_row);

    card = ui_create_card(page_container, "Accel");
    info_row = ui_create_card_info(card, LV_SYMBOL_SETTINGS, "XYZ", "--");
    label_bma.accel_xyz = card_value_label(info_row);
    info_row = ui_create_card_info(card, LV_SYMBOL_REFRESH, "G Force", "0.00g");
    label_bma.g_force = card_value_label(info_row);
    info_row = ui_create_card_info(card, LV_SYMBOL_REFRESH, "Peak", "0.00g");
    label_bma.peak_g = card_value_label(info_row);

    timer = lv_timer_create(bma_update_timer_cb, 250, NULL);
    if (timer) {
        lv_timer_ready(timer);
    }

#ifdef USING_TOUCHPAD
    quit_btn  = create_floating_button([](lv_event_t*e) {
        hw_feedback();
        back_event_handler(e);
    }, NULL);
#endif

}

void ui_sensor_exit(lv_obj_t *parent)
{

}

app_t ui_sensor_main = {
    .setup_func_cb = ui_sensor_enter,
    .exit_func_cb = ui_sensor_exit,
    .user_data = nullptr,
};

#endif /* EXCLUDE_IMU */
