/**
 * @file  from_phone.h
 * @brief Reads what the phone writes (ToRadio). It is input of a stranger and may be anything.
 */
#pragma once

#include "services/mesh/mesh.h"

#include <optional>
#include <string_view>

namespace mesh_phone {

inline constexpr size_t LONGEST_MESSAGE = 512;     /* in both directions */
inline constexpr uint32_t ADMIN_PORT = 6;          /* what is for the settings of the node */

struct PhonePacket {
    mesh::NodeNumber to;
    uint32_t channel, id;
    std::optional<mesh::DataMessage> data;      /* lies in what was read. Nothing: it is hidden, or makes no sense */
};

enum class Wish : uint8_t { Unknown, Packet, Everything, Heartbeat, Goodbye };

struct FromPhone {
    Wish wish;                  /* Unknown: a sound message of a kind that the watch does not know */
    PhonePacket packet;         /* of Packet */
    uint32_t config_id;         /* of Everything: is said again at the end */
};

/* Nothing: it is broken. */
std::optional<FromPhone> read_from_phone(std::string_view message);

/* A setting that the phone asks for or changes. */
struct AdminMessage {
    uint32_t kind;              /* the number of its field. 0: none */
    uint64_t value;             /* of a number */
    std::string_view bytes;     /* of a message in it; lies in what was read */
};

std::optional<AdminMessage> read_admin(std::string_view payload);

}   // namespace mesh_phone
