/**
 * @file  message_box.h
 * @brief A message or a question over everything, with buttons to answer it.
 */
#pragma once

#include "message_style.h"

#include <lvgl.h>

#include <cstddef>
#include <functional>
#include <initializer_list>
#include <memory>

/* A member of the screen that asks, used again for each message. It goes with its owner. UI thread only.
 *
 * `answered` gets the number of the button, counted from 0. The last button is the one that changes nothing, such as
 * "Cancel" or "Close": going back answers with it. The message is gone by then, so `answered` may open the next one,
 * and destroy any object, this one too. Nobody hears it after close(), or when the owner goes.
 *
 *     MessageBox delete_{ [this](size_t button) { if (button == 0) delete_file(); } };
 *     delete_.open("Delete file", "This cannot be undone.", { "Delete", "Cancel" }); */
class MessageBox {
public:
    MessageBox() = default;
    explicit MessageBox(std::function<void(size_t button)> answered);
    ~MessageBox() { close(); }
    MessageBox(const MessageBox &) = delete;
    MessageBox &operator=(const MessageBox &) = delete;

    /* In place of the one that is still open, which nobody answers then. Never throws, so it may be called in a callback of
     * LVGL. There has to be one button at least.
     * What the encoder or a key holds down hears that its press is over (key_holder.h); it may close or destroy this.
     * false: LVGL's memory has no block of UI_ROOM_FOR_MESSAGE (message_view.h) left. A toast says so then, an open message
     * stays, and no answer will come. */
    bool open(const char *title, const char *text, std::initializer_list<const char *> buttons,
              MessageStyle style = MessageStyle::Usual);
    void close();
    bool is_open() const { return box_ != nullptr; }

    /* Of the one that is open, when what it says is no longer true. The title, the buttons and what is focused stay. */
    void change_text(const char *text);

    /* A finger would reach the one that is open: over its middle lies nothing else, such as a ringing alarm, or what takes the
     * touches of a dark display. */
    bool is_on_top() const;
    /* Since it was opened or got another text, or somebody last touched it, pressed a key on it or turned the encoder. Not
     * lv_display_get_inactive_time(), which stands still while something keeps the display lit. */
    uint32_t unused_ms() const { return lv_tick_elaps(used_at_ms_); }

private:
    /* Shared, because `answered` may destroy this object while it runs. */
    typedef std::shared_ptr<const std::function<void(size_t)>> Listener;

    bool show(const char *title, const char *text, std::initializer_list<const char *> buttons, MessageStyle style);

    static void answered_cb(lv_event_t *event);
    static void gone_cb(lv_event_t *event);
    static void used_cb(lv_event_t *event);
    void notice_use();

    Listener answered_;
    lv_obj_t *box_ = nullptr;
    uint32_t used_at_ms_ = 0;
};
