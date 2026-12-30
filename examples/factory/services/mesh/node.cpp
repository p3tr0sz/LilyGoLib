#include "node.h"

#include "packet_header.h"
#include "readable_text.h"

#include <cstdio>
#include <cstring>

namespace mesh {

static constexpr NodeNumber FIRST_FREE = 10;        /* those below have a meaning of their own */

/* FNV-1a over the address, begun with a letter of our own. */
NodeNumber node_number(const MacAddress &mac)
{
    NodeNumber hash = (2166136261u ^ 'W') * 16777619u;
    for (const uint8_t byte : mac) hash = (hash ^ byte) * 16777619u;
    return hash < FIRST_FREE || hash == EVERYBODY ? FIRST_FREE + mac[5] : hash;
}

uint8_t relay_byte(NodeNumber number)
{
    const uint8_t last = number & 0xFF;
    return last ? last : 0xFF;
}

void write_node_id(NodeNumber number, NodeIdText &text)
{
    snprintf(text, sizeof(text), "!%08x", static_cast<unsigned>(number));
}

static NodeNames names_with(const char *kind, NodeNumber number)
{
    NodeNames names;
    const unsigned end = number & 0xFFFF;
    snprintf(names.long_name, sizeof(names.long_name), "%s %04x", kind, end);
    snprintf(names.short_name, sizeof(names.short_name), "%04x", end);
    return names;
}

NodeNames names_by_number(NodeNumber number) { return names_with("Node", number); }

static bool is_blank(const char *text)
{
    return text[strspn(text, " ")] == '\0';
}

NodeNames names_from(const char *long_name, const char *short_name, NodeNumber number)
{
    NodeNames names = names_with("Watch", number);
    if (!is_blank(long_name)) copy_readable(long_name, names.long_name, LONGEST_OWN_LONG_NAME + 1);
    if (!is_blank(short_name)) copy_readable(short_name, names.short_name, sizeof(names.short_name));
    return names;
}

bool operator==(const NodeNames &a, const NodeNames &b)
{
    return !strcmp(a.long_name, b.long_name) && !strcmp(a.short_name, b.short_name);
}

}   // namespace mesh
