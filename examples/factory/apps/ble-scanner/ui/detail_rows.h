/**
 * @file  detail_rows.h
 * @brief The eight lines about one device, in a card on any page. The values live here and the labels follow them, so
 *        nobody has to know whether that page is still there.
 */
#pragma once

#include "apps/ble-scanner/domain/device_details.h"

#include <lvgl.h>
#include <array>

namespace ble_scanner {

class DetailRows {
public:
    DetailRows();                   /* "--" everywhere */
    ~DetailRows();                  /* lets go of the labels that are still there */
    DetailRows(const DetailRows &) = delete;
    DetailRows &operator=(const DetailRows &) = delete;

    void show(const DeviceDetails &details);

    /* May be called for a new card at any time. */
    void build(lv_obj_t *card);

private:
    struct Value {
        lv_subject_t subject;
        DeviceDetails::Text text;
    };

    std::array<Value, DeviceDetails::COUNT> values_;
};

/* An info row whose value ends in dots where it is too long. Returns the label of the value. */
lv_obj_t *create_value_row(lv_obj_t *card, const char *icon, const char *title, const char *value);

}   // namespace ble_scanner
