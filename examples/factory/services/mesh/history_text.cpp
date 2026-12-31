#include "history_text.h"

#include "packet_header.h"
#include "readable_text.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <optional>

namespace mesh {

static constexpr std::string_view NODE = "node", MESSAGE = "message";
static constexpr size_t NODE_PARTS = 9, MESSAGE_PARTS = 8, OLD_MESSAGE_PARTS = 6;
static constexpr int HAS_SAID_NAMES = 1, IS_IGNORED = 2;
static constexpr int NOT_KNOWN = -1;            /* as the number of hops */

static int signs_of(const Node &node) { return (node.has_said_names ? HAS_SAID_NAMES : 0) | (node.is_ignored ? IS_IGNORED : 0); }

static void append_node(std::string &text, const Node &node)
{
    char line[160];
    snprintf(line, sizeof(line), "node\t%08x\t%lld\t%d\t%d\t%d\t%d\t%s\t%s\n", static_cast<unsigned>(node.number),
             static_cast<long long>(node.heard_at), node.rssi_dbm, node.snr_db, node.hops ? *node.hops : NOT_KNOWN,
             signs_of(node), node.names.short_name, node.names.long_name);
    text += line;
}

static void append_message(std::string &text, const Message &message)
{
    char line[80];
    snprintf(line, sizeof(line), "message\t%08x\t%08x\t%lld\t%d\t%d\t%d\t", static_cast<unsigned>(message.from),
             static_cast<unsigned>(message.id), static_cast<long long>(message.at), static_cast<int>(message.delivery),
             message.channel, message.is_new);
    text += line;
    text += message.text;
    text += '\n';
}

std::string history_text(const NodeList &nodes, const Conversation &messages)
{
    std::string text;
    for (size_t i = nodes.count(); i > 0; i--) {
        if (const Node *const node = nodes.by_age(i - 1)) append_node(text, *node);
    }
    for (size_t i = messages.count(); i > 0; i--) append_message(text, messages.newest(i - 1));
    return text;
}

/* The parts of a line. The last one takes all that is left. */
template <size_t COUNT> static std::optional<std::array<std::string, COUNT>> parts_of(std::string_view line)
{
    std::array<std::string, COUNT> parts;
    for (size_t i = 0; i + 1 < COUNT; i++) {
        const size_t end = line.find('\t');
        if (end == std::string_view::npos) return std::nullopt;
        parts[i] = line.substr(0, end);
        line.remove_prefix(end + 1);
    }
    parts[COUNT - 1] = line;
    return parts;
}

static uint32_t hex_of(const std::string &part) { return static_cast<uint32_t>(strtoul(part.c_str(), nullptr, 16)); }
static int number_of(const std::string &part) { return static_cast<int>(strtol(part.c_str(), nullptr, 10)); }
static int64_t time_of(const std::string &part) { return strtoll(part.c_str(), nullptr, 10); }
static bool is_node(uint32_t number) { return number != 0 && number != EVERYBODY; }
static bool is_channel(int number) { return number >= 0 && number < static_cast<int>(MOST_CHANNELS); }

static void read_node(std::string_view line, NodeList &nodes)
{
    const auto parts = parts_of<NODE_PARTS>(line);
    if (!parts) return;
    const auto &[kind, number, heard_at, rssi, snr, hops, signs, short_name, long_name] = *parts;
    if (kind != NODE || !is_node(hex_of(number))) return;
    Node &node = nodes.heard(hex_of(number));
    node.heard_at = time_of(heard_at);
    node.rssi_dbm = static_cast<int16_t>(number_of(rssi));
    node.snr_db = static_cast<int8_t>(number_of(snr));
    if (number_of(hops) >= 0 && number_of(hops) <= MOST_HOPS) node.hops = static_cast<uint8_t>(number_of(hops));
    node.has_said_names = number_of(signs) & HAS_SAID_NAMES;
    if (number_of(signs) & IS_IGNORED) nodes.ignore(node.number);
    copy_readable(short_name, node.names.short_name, sizeof(node.names.short_name));
    copy_readable(long_name, node.names.long_name, sizeof(node.names.long_name));
}

static std::optional<Delivery> delivery_of(int number)
{
    if (number < static_cast<int>(Delivery::Heard) || number > static_cast<int>(Delivery::HeardAlone)) return std::nullopt;
    const Delivery delivery = static_cast<Delivery>(number);
    return delivery == Delivery::Waiting ? Delivery::NotSent : delivery;
}

/* A text has no tabs, so their number tells the versions apart. */
static std::optional<std::array<std::string, MESSAGE_PARTS>> message_parts_of(std::string_view line)
{
    if (auto parts = parts_of<MESSAGE_PARTS>(line)) return parts;
    const auto old = parts_of<OLD_MESSAGE_PARTS>(line);
    if (!old) return std::nullopt;
    const auto &[kind, from, id, at, delivery, text] = *old;
    return { { kind, from, id, at, delivery, std::to_string(PUBLIC_CHANNEL), "0", text } };
}

static void read_message(std::string_view line, Conversation &messages)
{
    const auto parts = message_parts_of(line);
    if (!parts) return;
    const auto &[kind, from, id, at, delivery, channel, is_new, text] = *parts;
    const std::optional<Delivery> known_delivery = delivery_of(number_of(delivery));
    if (kind != MESSAGE || !is_node(hex_of(from)) || !known_delivery || !is_channel(number_of(channel))) return;
    Message message = Conversation::message(static_cast<ChannelNumber>(number_of(channel)), hex_of(from), hex_of(id), time_of(at),
                                            *known_delivery, text);
    message.is_new &= number_of(is_new) != 0;
    messages.add(message);
}

void read_history(std::string_view text, NodeList &nodes, Conversation &messages)
{
    /* A last line without its end was cut off. */
    for (size_t end; (end = text.find('\n')) != std::string_view::npos; text.remove_prefix(end + 1)) {
        read_node(text.substr(0, end), nodes);
        read_message(text.substr(0, end), messages);
    }
}

}   // namespace mesh
