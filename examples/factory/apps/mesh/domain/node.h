/**
 * @file  node.h
 * @brief What a node of the mesh is called: its number, the "!a1b2c3d4" made of it, and the two names a person gives it.
 */
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace mesh {

typedef uint32_t NodeNumber;
typedef std::array<uint8_t, 6> MacAddress;

/* Bytes of UTF-8. Current nodes cut a long name to 24, older ones sent up to 39. */
constexpr size_t LONGEST_LONG_NAME = 39, LONGEST_OWN_LONG_NAME = 24, LONGEST_SHORT_NAME = 4;

struct NodeNames {
    char long_name[LONGEST_LONG_NAME + 1];
    char short_name[LONGEST_SHORT_NAME + 1];
};

typedef char NodeIdText[sizeof("!a1b2c3d4")];

/* Always the same for a watch, but on purpose not the one that the Meshtastic firmware would give it, which is the end of the
 * address: nodes that once heard a public key for that number refuse everybody who has none. */
NodeNumber node_number(const MacAddress &mac);

/* The byte that stands for a node in a header (PacketHeader::relayed_by). Never 0, which means nobody. */
uint8_t relay_byte(NodeNumber number);

void write_node_id(NodeNumber number, NodeIdText &text);

/* Of another node until it says some: "Node c3d4" and "c3d4". */
NodeNames names_by_number(NodeNumber number);

/* Of this watch, as a person typed them, cut to what fits. An empty one is made of the number: "Watch c3d4", "c3d4". */
NodeNames names_from(const char *long_name, const char *short_name, NodeNumber number);

bool operator==(const NodeNames &a, const NodeNames &b);

}   // namespace mesh
