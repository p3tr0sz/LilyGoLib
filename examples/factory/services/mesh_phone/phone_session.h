/**
 * @file  phone_session.h
 * @brief One connection of a phone, whatever carries it: takes what the phone writes, and has the next message for it to read.
 *
 * UI thread only. It ends with the node (mesh::SharedNode::opened_count()).
 */
#pragma once

#include "admin_wishes.h"
#include "answers.h"
#include "awaited_texts.h"
#include "everything.h"
#include "news.h"

namespace mesh_phone {

/* All of it outlives the session. */
struct PhoneParts {
    mesh::MeshSession &node;
    PhoneClock &clock;
    Clock now;
};

class PhoneSession {
public:
    /* A phone that asks for the settings only gets news without the nodes after this. The app asks for them a moment later. */
    static constexpr uint32_t WAITS_FOR_NODES_MS = 10 * 1000;

    explicit PhoneSession(const PhoneParts &parts);
    PhoneSession(const PhoneSession &) = delete;
    PhoneSession &operator=(const PhoneSession &) = delete;

    /* false: the phone has to read first. So a flood waits outside. */
    bool can_take() const { return answers_.room() >= MOST_ANSWERS; }
    void take(std::string_view message);                /* only if it can. What makes no sense is dropped */

    size_t next(uint8_t *to);                           /* `to` has room for LONGEST_MESSAGE. 0: nothing to read now */

    bool has_ended() const { return has_ended_; }       /* the phone said goodbye */

private:
    void take_packet(const PhonePacket &packet);
    std::optional<RoutingError> take_text(const PhonePacket &packet);
    std::optional<RoutingError> send(const PhonePacket &packet);
    std::optional<RoutingError> queue(const PhonePacket &packet, const mesh::Message *known);
    bool is_time_for_news() const;

    PhoneParts parts_;
    PhoneVoice voice_;
    Everything everything_;
    AwaitedTexts awaited_;
    News news_;
    Answers answers_;
    std::optional<uint32_t> settings_told_at_ms_;
    bool knows_nodes_ = false;
    bool has_ended_ = false;
};

}   // namespace mesh_phone
