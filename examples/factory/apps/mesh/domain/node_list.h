/**
 * @file  node_list.h
 * @brief The other nodes that were heard. When it is full, one makes room: the one heard longest ago of those
 *        without a name, so that a crowd of strangers does not push out the nodes a person knows.
 */
#pragma once

#include "node.h"

#include <cstddef>
#include <optional>

namespace mesh {

struct Node {
    NodeNumber number;              /* 0: an empty place */
    NodeNames names;
    bool has_said_names;            /* false: they are made of its number */
    std::optional<uint32_t> asked_at_ms;    /* for its names, since the app was opened */
    int16_t rssi_dbm;               /* of its last packet, or of the node that passed that one on */
    int8_t snr_db;
    std::optional<uint8_t> hops;    /* 0: heard directly */
    int64_t heard_at;               /* in seconds of the time of day. 0: the watch did not know the time */
    uint32_t order;                 /* the higher, the later it was heard */
};

class NodeList {
public:
    static constexpr size_t MOST = 64;

    /* `places`: MOST of them, empty. They outlive the list. */
    explicit NodeList(Node *places) : places_(places) {}

    /* The node with this number, a new one if there is none yet, and it becomes the one heard last. */
    Node &heard(NodeNumber number);

    const Node *find(NodeNumber number) const;
    size_t count() const;

    /* The one heard last is number 0. nullptr: there are fewer. */
    const Node *by_age(size_t index) const;

private:
    Node *places_;
    uint32_t last_order_ = 0;
};

}   // namespace mesh
