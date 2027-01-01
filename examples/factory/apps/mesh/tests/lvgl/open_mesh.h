/**
 * @file  open_mesh.h
 * @brief The app on real LVGL with a radio that hears what the test says, and what a person does on it.
 */
#pragma once

#include "apps/mesh/ui/screens.h"
#include "fake_node_parts.h"
#include "ui_kit/cards.h"
#include "ui_kit/tests/lvgl/app_on_page.h"
#include "ui_kit/tests/lvgl/back_button.h"
#include "ui_kit/tests/lvgl/lvgl_memory.h"

namespace mesh {

constexpr NodeNumber ANNA = 0xa1b2c3d4;

class OpenMesh : public AppOnPage {
public:
    OpenMesh() : OpenMesh(true) {}
    explicit OpenMesh(bool radio_can_start)
    {
        mesh.radio.can_start = radio_can_start;
        open_again();
    }
    ~OpenMesh() { close(); }        /* it uses the members below */

    void open_again()
    {
        ScriptedScreen::get();      /* the node has a timer of LVGL */
        mesh.open();
        AppInstance app = create_mesh_screen(mesh.parts());
        power = app.power;
        open(std::move(app.screen));
    }

    void close()
    {
        AppOnPage::close();
        mesh.close();
    }

    void hear_text(const std::string &text, NodeNumber from = ANNA)
    {
        mesh.radio.hear_text(from, ++last_id_, text);
        run(100);
    }

    /* A position, which the watch does not read: only the node is new. */
    void hear_node(NodeNumber from)
    {
        mesh.radio.hear(from, ++last_id_, 3, "");
        run(100);
    }

    lv_obj_t *text(const char *text) { return find_text(whole_page(), text); }
    bool shows(const char *text) { return this->text(text) != nullptr; }
    void click(lv_obj_t *widget)
    {
        lv_obj_send_event(widget, LV_EVENT_CLICKED, nullptr);
        run(100);
    }
    void click_row(const char *title) { click(lv_obj_get_parent(text(title))); }
    void click_found(const char *title) { click(lv_obj_get_parent(lv_obj_get_parent(text(title)))); }    /* a row with two lines */
    std::string value(const char *title) { return whole_text(ui_row_control(lv_obj_get_parent(text(title)))); }
    lv_obj_t *field(const char *title) { return ui_row_control(lv_obj_get_parent(text(title))); }

    /* From the first page, until it is in place. */
    void open_channel()
    {
        click_row("Channels");
        click_found("Public channel");
        run(400);
    }

    void type(const char *title, const char *typed)
    {
        lv_textarea_set_text(field(title), typed);
        lv_obj_send_event(field(title), LV_EVENT_READY, nullptr);
        run(100);
    }

    void go_back()
    {
        lv_obj_send_event(last_back_button(), LV_EVENT_CLICKED, nullptr);
        run(400);
    }

    FakeNodeParts mesh;
    PowerListener *power = nullptr;

private:
    uint32_t last_id_ = 0;
};

inline lv_area_t place_of(lv_obj_t *widget)
{
    lv_obj_update_layout(widget);
    lv_area_t place;
    lv_obj_get_coords(widget, &place);
    return place;
}

/* What moves under the finger when a list is longer than the display. */
inline lv_obj_t *scrolled_by(lv_obj_t *widget)
{
    lv_obj_update_layout(widget);
    while (lv_obj_get_scroll_bottom(widget) <= 0) widget = lv_obj_get_parent(widget);
    return widget;
}

/* The row whose label this is. */
inline lv_obj_t *row_of(lv_obj_t *label) { return lv_obj_get_parent(lv_obj_get_parent(label)); }

}   // namespace mesh
