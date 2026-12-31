/**
 * @file  channels_page.h
 * @brief The list of channels: what was said last on each, and how much of it is new. Each opens its page.
 */
#pragma once

#include "channel_page.h"

namespace mesh {

class ChannelsPage {
public:
    explicit ChannelsPage(MeshSession &session) : session_(session), channel_page_(session) {}

    void open(lv_obj_t *from);
    bool is_open() const { return page_.content() != nullptr; }
    void show_changes();        /* while it is open, also of the page of a channel over it */

private:
    void draw();

    static_assert(MOST_CHANNELS <= RowList::MOST_ROWS, "one could never be opened");

    MeshSession &session_;
    std::optional<uint32_t> drawn_;             /* version of the session */
    RowList channels_{ [this](const RowKey &key, lv_obj_t *row) { channel_page_.open(static_cast<ChannelNumber>(key.id), row); } };
    SubPage page_;
    ChannelPage channel_page_;                  /* over page_ */
};

}   // namespace mesh
