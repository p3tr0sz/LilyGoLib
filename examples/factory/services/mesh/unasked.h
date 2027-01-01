/**
 * @file  unasked.h
 * @brief What the watch says by itself, without a person who wants it: whether it may, and how it is taken back.
 *
 * A silent watch says nothing of it. Strangers can cause any amount, so most of the hour stays for what a person writes.
 */
#pragma once

#include "node_list.h"
#include "settings_text.h"
#include "transmitter.h"

namespace mesh {

class Unasked {
public:
    static constexpr uint32_t ASKS_EVERY_MS = 2 * 60 * 1000;            /* for a name, whoever it is that has none */
    static constexpr uint32_t SAME_NODE_AGAIN_MS = 30 * 60 * 1000;      /* current firmware answers the same node once in 12 hours */

    /* All of it outlives this. */
    Unasked(const Settings &settings, Transmitter &transmitter, Clock now)
        : settings_(settings), transmitter_(transmitter), now_(now) {}

    bool may_say_name() const { return may_speak(PARTS_FOR_NAMES); }
    bool may_confirm() const { return may_speak(PARTS_FOR_CONFIRMATIONS); }
    bool may_ask_for_names(const Node &of) const;

    void asked_for_names(Node &of);                                     /* it was possible */
    void said(uint32_t packet, NodeNumber to) { last_ = { packet, to }; }

    /* Takes back what was said last, unless it was begun, or is not for that node. Nothing: it was not dropped. */
    std::optional<Finished> drop() { return transmitter_.drop(last_.packet); }
    std::optional<Finished> drop_for(NodeNumber to) { return last_.to == to ? drop() : std::nullopt; }

private:
    /* As in Transmitter::has_time_to_spare(). Confirmations stop earlier, or the names would have no time left. */
    static constexpr uint32_t PARTS_FOR_NAMES = 2, PARTS_FOR_CONFIRMATIONS = 4;

    bool may_speak(uint32_t parts) const;

    const Settings &settings_;
    Transmitter &transmitter_;
    Clock now_;
    struct {
        uint32_t packet;
        NodeNumber to;
    } last_ = {};
    std::optional<uint32_t> asked_at_ms_;
};

}   // namespace mesh
