/**
 * @file  node_info.h
 * @brief The message with which a node says what it is called.
 */
#pragma once

#include "node.h"

#include <optional>
#include <string_view>

namespace mesh {

/* For this watch: a T-Watch Ultra that passes nothing on and cannot read messages to it alone. Returns the size, 0 if there is
 * not enough room. */
size_t write_own_node_info(NodeNumber number, const NodeNames &names, uint8_t *buffer, size_t room);

/* The names in it, safe to show; one that is missing is made of `number`. Nothing: no such message. */
std::optional<NodeNames> read_node_info(std::string_view bytes, NodeNumber number);

}   // namespace mesh
