/**
 * @file  memory_graph_view.cpp
 * @brief The memory graph as a widget (memory_graph_view.h).
 */
#include "memory_graph_view.h"

#include "apps/monitor/application/memory_words.h"
#include "shared_widgets.h"
#include "ui_kit/fonts.h"
#include "ui_kit/made.h"

static constexpr int32_t kColumnWidth = 3;
static constexpr int32_t kPlotWidth = (int32_t)MemoryGraph::kColumns * kColumnWidth;
static constexpr int32_t kPlotHeight = 120;
static constexpr int32_t kLineWidth = 3;
static constexpr int32_t kBluetoothKb = 20;

namespace {

lv_obj_t *plain_box(lv_obj_t *parent, int32_t width, int32_t height)
{
    lv_obj_t *box = ui_made(lv_obj_create(parent));
    lv_obj_remove_style_all(box);
    lv_obj_set_size(box, width, height);
    lv_obj_remove_flag(box, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE));
    return box;
}

lv_obj_t *axis_label(lv_obj_t *parent, const char *text)
{
    lv_obj_t *label = ui_made(lv_label_create(parent));
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, ui_caption_font(), 0);
    lv_obj_set_style_text_color(label, look::quiet_text(), 0);
    return label;
}

/* Draws into the plot, whose lower edge is 0 KB. */
class Pen {
public:
    Pen(lv_layer_t *layer, const lv_area_t &area, uint16_t top_kb) : layer_(layer), area_(area), top_kb_(top_kb)
    {
        lv_draw_rect_dsc_init(&fill_);
    }

    int32_t y(uint16_t kb) const
    {
        return area_.y2 - (int32_t)LV_MIN(kb, top_kb_) * (kPlotHeight - kLineWidth) / top_kb_;
    }
    int32_t bottom() const { return area_.y2; }

    void ink(lv_color_t color, lv_opa_t opa)
    {
        fill_.bg_color = color;
        fill_.bg_opa = opa;
    }

    /* From column `from` up to, without, column `to`; both edges in y included. */
    void box(size_t from, size_t to, int32_t y1, int32_t y2)
    {
        const lv_area_t box = { area_.x1 + (int32_t)from * kColumnWidth, y1,
                                area_.x1 + (int32_t)to * kColumnWidth - 1, y2 };
        lv_draw_rect(layer_, &fill_, &box);
    }

private:
    lv_layer_t *layer_;
    lv_area_t area_;
    uint16_t top_kb_;
    lv_draw_rect_dsc_t fill_;
};

using Figure = uint16_t GraphColumn::*;

/* Calls draw(from, to, y) for each stretch of columns that end up at the same height, gaps left out. */
template <typename Draw> void each_stretch(const MemoryGraph &graph, const Pen &pen, Figure figure, Draw draw)
{
    for (size_t from = 0, to; from < graph.columns.size(); from = to) {
        to = from + 1;
        if (graph.columns[from].is_gap()) continue;
        const int32_t y = pen.y(graph.columns[from].*figure);
        while (to < graph.columns.size() && !graph.columns[to].is_gap() && pen.y(graph.columns[to].*figure) == y) to++;
        draw(from, to, y);
    }
}

void draw_area(const MemoryGraph &graph, Pen &pen)
{
    each_stretch(graph, pen, &GraphColumn::largest_kb, [&](size_t from, size_t to, int32_t y) {
        pen.ink(look::accent(), LV_OPA_50);
        pen.box(from, to, y, pen.bottom());
        pen.ink(look::accent(), LV_OPA_COVER);
        pen.box(from, to, y, LV_MIN(y + kLineWidth - 1, pen.bottom()));
    });
}

/* One line: a stretch reaches up or down to the one it touches. */
void draw_line(const MemoryGraph &graph, Pen &pen)
{
    size_t last_to = 0;
    int32_t last_y = 0;
    pen.ink(look::text(), LV_OPA_COVER);
    each_stretch(graph, pen, &GraphColumn::free_kb, [&](size_t from, size_t to, int32_t y) {
        pen.box(from, to, y - kLineWidth + 1, y);
        if (from > 0 && last_to == from) pen.box(from, from + 1, LV_MIN(y, last_y) - kLineWidth + 1, LV_MAX(y, last_y));
        last_to = to;
        last_y = y;
    });
}

void draw_bluetooth_need(const MemoryGraph &graph, Pen &pen)
{
    static constexpr size_t kDash = 4;
    const int32_t y = pen.y(kBluetoothKb);
    pen.ink(look::text(), LV_OPA_60);
    for (size_t at = 0; at < graph.columns.size(); at += 2 * kDash) pen.box(at, at + kDash, y, y);
}

}  // namespace

void MemoryGraphView::build(lv_obj_t *parent)
{
    lv_obj_t *box = plain_box(parent, LV_PCT(100), kPlotHeight);
    plot_ = plain_box(box, kPlotWidth, kPlotHeight);
    lv_obj_add_event_cb(plot_, draw_cb, LV_EVENT_DRAW_MAIN, this);
    top_ = axis_label(box, "");
    lv_obj_align(top_, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_obj_align(axis_label(box, "0"), LV_ALIGN_BOTTOM_RIGHT, 0, 0);

    lv_obj_t *times = plain_box(parent, kPlotWidth, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_top(times, 4, 0);
    start_ = axis_label(times, "");
    lv_obj_align(axis_label(times, "now"), LV_ALIGN_TOP_RIGHT, 0, 0);
}

void MemoryGraphView::show(const MemoryGraph &graph)
{
    if (graph_ == graph) return;
    graph_ = graph;
    ui_label_set_text_if_changed(top_, std::to_string(graph.top_kb).c_str());
    ui_label_set_text_if_changed(start_, memory_words::graph_start(graph).c_str());
    lv_obj_invalidate(plot_);
}

void MemoryGraphView::draw_cb(lv_event_t *event)
{
    lv_area_t area;
    lv_obj_get_coords(lv_event_get_target_obj(event), &area);
    static_cast<const MemoryGraphView *>(lv_event_get_user_data(event))->draw(lv_event_get_layer(event), area);
}

void MemoryGraphView::draw(lv_layer_t *layer, const lv_area_t &area) const
{
    if (graph_.top_kb == 0) return;                 /* nothing to show yet */
    Pen pen(layer, area, graph_.top_kb);
    pen.ink(look::line(), LV_OPA_COVER);
    pen.box(0, graph_.columns.size(), pen.bottom(), pen.bottom());
    draw_area(graph_, pen);
    draw_bluetooth_need(graph_, pen);
    draw_line(graph_, pen);
}
