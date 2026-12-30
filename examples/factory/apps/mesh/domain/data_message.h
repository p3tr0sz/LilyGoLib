/**
 * @file  data_message.h
 * @brief What is hidden in a packet: for which part of the receiver it is, and the bytes for that part.
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

namespace mesh {

/* Others exist; the watch does not read those. */
enum class Port : uint32_t { Text = 1, NodeInfo = 4, Routing = 5 };

struct DataMessage {
    uint32_t port;                  /* any number, not only those of Port */
    std::string_view payload;       /* lies in what was read */
    bool wants_response;
    uint32_t emoji;                 /* not 0: the text is a reaction to another message */
    uint32_t answer_to = 0;         /* the number of the packet it answers. 0: none */
    bool has_permissions = false;   /* read only: the sender has current firmware, see hops_of() */
};

/* Returns the size, 0 if there is not enough room. It says that the message may not be handed on to the internet. */
size_t write_data(const DataMessage &message, uint8_t *buffer, size_t room);

/* Nothing: no such message, for example because it was decrypted with the wrong key. */
std::optional<DataMessage> read_data(std::string_view bytes);

}   // namespace mesh
