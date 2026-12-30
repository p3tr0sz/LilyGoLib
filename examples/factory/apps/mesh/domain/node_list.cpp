#include "node_list.h"

#include <algorithm>

namespace mesh {

const Node *NodeList::find(NodeNumber number) const
{
    const Node *const end = places_ + MOST;
    const Node *const found = std::find_if<const Node *>(places_, end, [number](const Node &node) { return node.number == number; });
    return number && found != end ? found : nullptr;
}

/* An empty place has no name and the order 0, so it is taken before any node has to go. */
static bool goes_before(const Node &a, const Node &b)
{
    return a.has_said_names != b.has_said_names ? !a.has_said_names : a.order < b.order;
}

Node &NodeList::heard(NodeNumber number)
{
    Node *node = const_cast<Node *>(find(number));
    if (!node) {
        node = std::min_element(places_, places_ + MOST, goes_before);
        *node = {};
        node->number = number;
        node->names = names_by_number(number);
    }
    node->order = ++last_order_;
    return *node;
}

size_t NodeList::count() const
{
    return static_cast<size_t>(std::count_if(places_, places_ + MOST, [](const Node &node) { return node.number != 0; }));
}

const Node *NodeList::by_age(size_t index) const
{
    const auto is_wanted = [&](const Node &node) {
        const auto is_later = [&](const Node &other) { return other.order > node.order; };
        return node.number && std::count_if(places_, places_ + MOST, is_later) == static_cast<ptrdiff_t>(index);
    };
    const Node *const found = std::find_if(places_, places_ + MOST, is_wanted);
    return found == places_ + MOST ? nullptr : found;
}

}   // namespace mesh
