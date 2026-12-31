/**
 * @file  channel_page.h
 * @brief The page of one channel: a line to write on top, below it what was said on it, the newest first. Each message has a page.
 */
#pragma once

#include "row_list.h"
#include "screen_keyboard.h"
#include "ui_kit/sub_page.h"

namespace mesh {

class ChannelPage {
public:
    explicit ChannelPage(MeshSession &session) : session_(session) {}

    void open(ChannelNumber channel, lv_obj_t *from);
    bool is_open() const { return page_.content() != nullptr; }

    /* While it is open, and the display is lit: what it shows then is not new any more. */
    void show_changes();

private:
    static void typed_cb(lv_event_t *event);
    void build(lv_obj_t *page);
    void draw();
    void send();
    void open_message(const RowKey &key, lv_obj_t *row);

    MeshSession &session_;
    ChannelNumber channel_ = PUBLIC_CHANNEL;
    ScreenKeyboard keyboard_;
    lv_obj_t *text_ = nullptr;                  /* while the page is open */
    std::optional<uint32_t> drawn_;             /* version of the session */
    RowList messages_{ [this](const RowKey &key, lv_obj_t *row) { open_message(key, row); } };
    SubPage page_;
    SubPage message_page_;                      /* over page_ */
};

}   // namespace mesh
