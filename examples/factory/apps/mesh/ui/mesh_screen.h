/**
 * @file  mesh_screen.h
 * @brief The first page: what the radio does, and the ways to the channels, the nodes and the names of the watch. It has the same rows
 *        however much is said. Each node has a page of its own.
 */
#pragma once

#include "channels_page.h"
#include "names_page.h"
#include "row_list.h"
#include "screens.h"
#include "ui_kit/owned.h"

namespace mesh {

class MeshScreen final : public AppScreen, public PowerListener, private NewTexts {
public:
    explicit MeshScreen(const ScreenParts &parts);

    void build(lv_obj_t *root) override;

    /* The watch stays a node of the mesh in the dark, only nothing is drawn. */
    void screen_off() override { is_dark_ = true; }
    void screen_on() override;

private:
    static void tick_cb(lv_timer_t *timer);
    static void channels_cb(lv_event_t *event);
    static void nodes_cb(lv_event_t *event);
    static void names_cb(lv_event_t *event);
    static void silent_cb(lv_event_t *event);
    static void listening_cb(lv_event_t *event);
    static void ignore_cb(lv_event_t *event);
    static void announce_cb(lv_event_t *event);

    void heard(const Message &message, const NodeNames &from) override;
    void seen() override { notice_.seen(); }
    void build_choices(lv_obj_t *card);
    void show();
    void show_changes();
    void show_status();
    void show_links();
    void draw_nodes();
    void ignore_or_not(lv_obj_t *ignored);
    void open_nodes(lv_obj_t *from);
    void open_node(const RowKey &key, lv_obj_t *row);

    NewTexts &notice_;
    MeshSession session_;
    bool is_dark_ = false;
    lv_obj_t *status_ = nullptr, *channels_link_ = nullptr, *nodes_link_ = nullptr, *names_link_ = nullptr;
    NodeNumber opened_node_ = 0;    /* the one on node_page_ */
    std::optional<uint32_t> drawn_nodes_;                               /* version of the session */
    std::optional<std::pair<uint32_t, uint32_t>> linked_;               /* versions of messages and nodes */
    RowList nodes_{ [this](const RowKey &key, lv_obj_t *row) { open_node(key, row); } };
    static_assert(NodeList::MOST_IGNORED <= RowList::MOST_ROWS, "one could never be listened to again");
    RowList ignored_{ [this](const RowKey &key, lv_obj_t *row) { open_node(key, row); } };
    lv_obj_t *ignored_card_ = nullptr;
    ChannelsPage channels_page_{ session_ };
    NamesPage names_page_{ session_ };
    SubPage nodes_page_;
    SubPage node_page_;             /* over nodes_page_ */
    OwnedTimer timer_;
};

}   // namespace mesh
