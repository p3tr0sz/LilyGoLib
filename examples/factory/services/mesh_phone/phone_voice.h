/**
 * @file  phone_voice.h
 * @brief Says one thing about the node to the phone, as a whole message with a number of its own.
 */
#pragma once

#include "from_phone.h"
#include "phone_clock.h"
#include "routing_error.h"
#include "to_phone.h"

namespace mesh_phone {

/* All of it outlives this. Each function returns the size of the message; `to` has room for LONGEST_MESSAGE. */
class PhoneVoice {
public:
    PhoneVoice(const mesh::MeshSession &node, const PhoneClock &clock) : node_(node), clock_(clock) {}

    size_t say(Kind kind, std::string_view part, uint8_t *to);
    size_t say_all_was_said(uint32_t config_id, uint8_t *to);

    size_t say_my_info(uint8_t *to);
    size_t say_metadata(uint8_t *to);
    size_t say_channel(size_t place, uint8_t *to);
    size_t say_config(uint32_t kind, uint8_t *to);
    size_t say_module_config(uint32_t kind, uint8_t *to);
    size_t say_own_node(uint8_t *to);
    size_t say_node(const mesh::Node &node, uint8_t *to);
    size_t say_queue_status(uint32_t packet_id, bool was_taken, uint8_t *to);

    size_t say_text(const mesh::Message &message, uint8_t *to);
    size_t say_outcome(uint32_t packet_id, RoutingError error, uint8_t *to);

    /* The answer to an admin message: a packet from the node to itself. `kind`: the number of its field. */
    size_t say_admin(uint32_t packet_id, uint32_t kind, std::string_view part, uint8_t *to);

    const mesh::MeshSession &node() const { return node_; }

private:
    size_t say_to_itself(uint32_t packet_id, uint32_t port, std::string_view payload, uint8_t *to);

    const mesh::MeshSession &node_;
    const PhoneClock &clock_;
    uint32_t number_ = 0;
};

/* A channel by its place. nullptr: that place is free. */
const mesh::Channel *channel_at(const mesh::MeshSession &node, size_t place);

}   // namespace mesh_phone
