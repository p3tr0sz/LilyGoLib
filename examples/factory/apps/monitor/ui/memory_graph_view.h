/**
 * @file  memory_graph_view.h
 * @brief The memory graph as a widget: the largest block as a filled area, free memory as a line over it, and a dashed
 *        line at what Bluetooth needs. Times without samples stay empty.
 */
#pragma once

#include "apps/monitor/application/memory_graph.h"

#include <lvgl.h>

class MemoryGraphView {
public:
    /* The widget belongs to `parent` and draws from this object, which must live as long as it is drawn. */
    void build(lv_obj_t *parent);
    /* Repaints only when something changed. */
    void show(const MemoryGraph &graph);

private:
    static void draw_cb(lv_event_t *event);
    void draw(lv_layer_t *layer, const lv_area_t &area) const;

    MemoryGraph graph_;
    lv_obj_t *plot_ = nullptr;
    lv_obj_t *top_ = nullptr;
    lv_obj_t *start_ = nullptr;
};
