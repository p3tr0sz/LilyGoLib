#include "node_list.h"

#include <algorithm>
#include <tuple>

namespace mesh {

const Node *NodeList::find(NodeNumber number) const
{
    const Node *const end = places_ + MOST;
    const Node *const found = std::find_if<const Node *>(places_, end, [number](const Node &node) { return node.number == number; });
    return number && found != end ? found : nullptr;
}

bool NodeList::is_ignored(NodeNumber number) const
{
    const Node *const node = find(number);
    return node && node->is_ignored;
}

bool NodeList::ignore(NodeNumber number)
{
    Node *const node = const_cast<Node *>(find(number));
    const auto ignored = std::count_if(places_, places_ + MOST, [](const Node &other) { return other.is_ignored; });
    if (!node || (!node->is_ignored && ignored >= static_cast<ptrdiff_t>(MOST_IGNORED))) return false;
    return node->is_ignored = true;
}

void NodeList::listen_to(NodeNumber number)
{
    if (Node *const node = const_cast<Node *>(find(number))) node->is_ignored = false;
}

/* An empty place has no name and the order 0, so it is taken before any node has to go. */
static bool goes_before(const Node &a, const Node &b)
{
    return std::make_tuple(a.is_ignored, a.has_said_names, a.order) < std::make_tuple(b.is_ignored, b.has_said_names, b.order);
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

const Node *NodeList::first_after(uint32_t order) const
{
    const Node *first = nullptr;
    for (const Node *node = places_; node != places_ + MOST; node++) {
        if (node->number && node->order > order && (!first || node->order < first->order)) first = node;
    }
    return first;
}

size_t NodeList::count() const
{
    return static_cast<size_t>(std::count_if(places_, places_ + MOST, [](const Node &node) { return node.number != 0; }));
}

size_t NodeList::list(bool are_ignored, Listed &nodes) const
{
    size_t count = 0;
    for (const Node *node = places_; node != places_ + MOST; node++) {
        if (node->number && node->is_ignored == are_ignored) nodes[count++] = node;
    }
    std::sort(nodes.begin(), nodes.begin() + count, [](const Node *a, const Node *b) { return a->order > b->order; });
    return count;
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
