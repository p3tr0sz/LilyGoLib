/**
 * @file  to_phone.h
 * @brief Writes what the phone reads (FromRadio). Each function returns the size, 0 if there is not enough room.
 *
 * The parts are written without what is around them, because some of them are also the answer to an admin message.
 */
#pragma once

#include "services/mesh/mesh.h"

#include <array>
#include <optional>
#include <string_view>

namespace mesh_phone {

/* The kinds of FromRadio that the watch sends. */
enum class Kind : uint32_t {
    Packet = 2, MyInfo = 3, NodeInfo = 4, Config = 5, EverythingSaid = 7, ModuleConfig = 9, Channel = 10, QueueStatus = 11, Metadata = 13,
};

struct Buffer {
    uint8_t *bytes;
    size_t room;
};

/* A whole message. `number`: another one each time. */
size_t write_from_radio(uint32_t number, Kind kind, std::string_view part, const Buffer &to);
size_t write_everything_said(uint32_t number, uint32_t config_id, const Buffer &to);

size_t write_my_info(mesh::NodeNumber number, const mesh::MacAddress &mac, size_t nodes, const Buffer &to);
size_t write_metadata(const Buffer &to);
size_t write_queue_status(uint32_t packet_id, bool was_taken, const Buffer &to);

/* `heard_at`: in UTC, 0 if nobody knows. */
size_t write_node(const mesh::Node &node, uint32_t heard_at, const Buffer &to);
size_t write_own_node(mesh::NodeNumber number, const mesh::NodeNames &names, const Buffer &to);

/* One without a channel tells the phone that this place is free. */
size_t write_channel(size_t place, const mesh::Channel *channel, const Buffer &to);

struct PacketToPhone {
    mesh::NodeNumber from, to;
    uint32_t id;
    mesh::ChannelNumber channel;
    uint32_t heard_at;              /* in UTC, 0 if nobody knows */
    mesh::DataMessage data;
};
size_t write_packet(const PacketToPhone &packet, const Buffer &to);

}   // namespace mesh_phone
