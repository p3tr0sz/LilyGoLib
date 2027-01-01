/**
 * @file  node_list.h
 * @brief The other nodes that were heard. When it is full, one makes room: the one heard longest ago of those
 *        without a name, so that a crowd of strangers does not push out the nodes a person knows. One that is ignored stays, or it
 *        would be heard again.
 */
#pragma once

#include "node.h"

#include <array>
#include <cstddef>
#include <optional>

namespace mesh {

struct Node {
    NodeNumber number;              /* 0: an empty place */
    NodeNames names;
    bool has_said_names;            /* false: they are made of its number */
    bool is_ignored;                /* a person wants nothing of it */
    std::optional<uint32_t> asked_at_ms;    /* for its names, since the app was opened */
    int16_t rssi_dbm;               /* of its last packet, or of the node that passed that one on */
    int8_t snr_db;
    std::optional<uint8_t> hops;    /* 0: heard directly */
    int64_t heard_at;               /* in seconds of the time of day. 0: the watch did not know the time */
    uint32_t order;                 /* the higher, the later it was heard */
};

class NodeList {
public:
    static constexpr size_t MOST = 64, MOST_IGNORED = 20;       /* the others are for nodes that are heard */

    /* `places`: MOST of them, empty. They outlive the list. */
    explicit NodeList(Node *places) : places_(places) {}

    /* The node with this number, a new one if there is none yet, and it becomes the one heard last. */
    Node &heard(NodeNumber number);

    const Node *find(NodeNumber number) const;
    bool is_ignored(NodeNumber number) const;

    /* false: there is no such node, or there are MOST_IGNORED already. */
    bool ignore(NodeNumber number);
    void listen_to(NodeNumber number);

    size_t count() const;

    /* The one heard last is number 0. nullptr: there are fewer. */
    const Node *by_age(size_t index) const;

    /* Of those heard since the node with that Node::order the one that was heard first. nullptr: there is none. */
    const Node *first_after(uint32_t order) const;
    uint32_t last_order() const { return last_order_; }

    /* The one heard last comes first. Returns how many. */
    typedef std::array<const Node *, MOST> Listed;
    size_t listened_to(Listed &nodes) const { return list(false, nodes); }
    size_t ignored(Listed &nodes) const { return list(true, nodes); }

private:
    size_t list(bool are_ignored, Listed &nodes) const;

    Node *places_;
    uint32_t last_order_ = 0;
};

}   // namespace mesh
