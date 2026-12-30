/**
 * @file  history.h
 * @brief The nodes and messages of this and earlier openings of the app, and when they are written to their file.
 */
#pragma once

#include "conversation.h"
#include "node_list.h"
#include "core/app/typed_buffer.h"
#include "core/time/clock.h"
#include "text_file.h"

namespace mesh {

/* What the app declares. */
inline constexpr TypedBuffer<Node> NODES = { 0, "node list", NodeList::MOST, MemoryKind::Large };
inline constexpr TypedBuffer<Message> MESSAGES = { 1, "messages", Conversation::MOST, MemoryKind::Large };

class History {
public:
    /* The file takes a moment to write and wears the flash, so a new message waits for the ones that follow it. */
    static constexpr uint32_t SAVED_EVERY_MS = 60 * 1000;

    History(const AppMemory &memory, const TextFile &file, Clock now);

    bool load();            /* false: there is one that could not be read */
    bool is_known() const { return is_known_; }
    void message_changed() { has_new_message_ = true; }
    void node_changed() { has_new_node_ = true; }       /* no reason to write before the end */

    void tick();
    bool save_now();        /* at the end. true: all there is stands in the file */

private:
    BufferObjects<Node> node_places_;
    BufferObjects<Message> message_places_;

public:
    NodeList nodes{ node_places_.data() };
    Conversation messages{ message_places_.data() };

private:
    const TextFile &file_;
    Clock now_;
    bool is_known_ = false;         /* false: there is a file that could not be read, so it must not be overwritten */
    bool has_new_message_ = false, has_new_node_ = false;
    uint32_t saved_at_ms_ = 0;
};

}   // namespace mesh
