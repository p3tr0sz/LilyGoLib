#include "shown_texts.h"

#include <cstdio>

namespace mesh {

static constexpr int64_t MINUTE_S = 60, HOUR_S = 60 * MINUTE_S, DAY_S = 24 * HOUR_S;
static constexpr int8_t GOOD_SNR_DB = -7, FAIR_SNR_DB = -13;
static constexpr char DOT[] = " \xC2\xB7 ";

typedef char ShortText[24];

/* "14:32" of today, or how many days ago. */
static void write_time(int64_t at, TimeOfDay now, ShortText &text)
{
    const int64_t days = now ? *now / DAY_S - at / DAY_S : 0;
    if (at <= 0) snprintf(text, sizeof(text), "time not known");
    else if (days == 1) snprintf(text, sizeof(text), "yesterday");
    else if (days > 1 && days < 1000) snprintf(text, sizeof(text), "%d days ago", static_cast<int>(days));
    else if (days >= 1000) snprintf(text, sizeof(text), "long ago");
    else snprintf(text, sizeof(text), "%02d:%02d", static_cast<int>(at % DAY_S / HOUR_S), static_cast<int>(at % HOUR_S / MINUTE_S));
}

static void write_hops(const Node &node, ShortText &text)
{
    if (!node.hops) snprintf(text, sizeof(text), "hops not known");
    else if (*node.hops == 0) snprintf(text, sizeof(text), "direct");
    else snprintf(text, sizeof(text), *node.hops == 1 ? "%u hop" : "%u hops", static_cast<unsigned>(*node.hops));
}

static const char *short_word(Delivery delivery)
{
    switch (delivery) {
    case Delivery::Heard: break;
    case Delivery::Waiting: return "Waiting";
    case Delivery::Sent: return "Sent";
    case Delivery::PassedOn: return "Heard";
    case Delivery::NotSent: return "Not sent";
    case Delivery::HeardAlone: return "To you";
    }
    return "";
}

static const char *long_words(Delivery delivery)
{
    switch (delivery) {
    case Delivery::Heard: return "Received";
    case Delivery::Waiting: return "Waiting to be sent";
    case Delivery::Sent: return "Sent, not confirmed";
    case Delivery::PassedOn: return "Passed on by a node";
    case Delivery::HeardAlone: return "Received, to you alone";
    case Delivery::NotSent: break;
    }
    return "Not sent";
}

void write_new_count(size_t new_ones, NewCountText &text)
{
    if (new_ones) snprintf(text, sizeof(text), "%u new", static_cast<unsigned>(new_ones));
    else text[0] = '\0';
}

/* The name of the public one is that of a radio setting, which says nothing to a person. */
const char *channel_title(const Channel &channel)
{
    return is_public(channel) ? "Public channel" : channel.name;
}

/* The row has room for the beginning of a text, and not for half a letter. */
RowTexts channel_row(const Channel &channel, const Message *last, const NodeNames &who, size_t new_ones)
{
    RowTexts row;
    char said[sizeof(NodeNames::short_name) + sizeof(Message::text) + 2] = "Nothing heard yet";
    if (last) snprintf(said, sizeof(said), "%s: %s", is_heard(last->delivery) ? who.short_name : "You", last->text);
    snprintf(row.title, sizeof(row.title), "%s", channel_title(channel));
    copy_readable(said, row.detail, sizeof(row.detail));
    write_new_count(new_ones, row.value);
    return row;
}

RowTexts message_row(const Message &message, const NodeNames &who, TimeOfDay now)
{
    RowTexts row;
    ShortText time;
    write_time(message.at, now, time);
    snprintf(row.title, sizeof(row.title), "%s", message.text);
    snprintf(row.detail, sizeof(row.detail), "%s%s%s", is_heard(message.delivery) ? who.short_name : "You", DOT, time);
    snprintf(row.value, sizeof(row.value), "%s", short_word(message.delivery));
    return row;
}

RowTexts node_row(const Node &node, TimeOfDay now)
{
    RowTexts row;
    ShortText time, hops;
    write_time(node.heard_at, now, time);
    write_hops(node, hops);
    snprintf(row.title, sizeof(row.title), "%s", node.names.long_name);
    snprintf(row.detail, sizeof(row.detail), "%s%s%s", hops, DOT, time);
    if (node.is_ignored) snprintf(row.value, sizeof(row.value), "Ignored");
    else snprintf(row.value, sizeof(row.value), "%d dBm", node.rssi_dbm);
    return row;
}

std::array<Detail, 3> message_details(const Message &message, const NodeNames &who, TimeOfDay now)
{
    std::array<Detail, 3> details = { { { "From", "" }, { "Time", "" }, { "State", "" } } };
    ShortText time;
    write_time(message.at, now, time);
    snprintf(details[0].value, sizeof(details[0].value), "%s", who.long_name);
    snprintf(details[1].value, sizeof(details[1].value), "%s", time);
    snprintf(details[2].value, sizeof(details[2].value), "%s", long_words(message.delivery));
    return details;
}

std::array<Detail, 6> node_details(const Node &node, TimeOfDay now)
{
    std::array<Detail, 6> details = { { { "Short", "" }, { "Number", "" }, { "Signal", "" }, { "Over noise", "" }, { "Way", "" },
                                        { "Heard", "" } } };
    NodeIdText id;
    ShortText time, hops;
    write_node_id(node.number, id);
    write_hops(node, hops);
    write_time(node.heard_at, now, time);
    snprintf(details[0].value, sizeof(details[0].value), "%s", node.names.short_name);
    snprintf(details[1].value, sizeof(details[1].value), "%s", id);
    snprintf(details[2].value, sizeof(details[2].value), "%d dBm", node.rssi_dbm);
    snprintf(details[3].value, sizeof(details[3].value), "%d dB", node.snr_db);
    snprintf(details[4].value, sizeof(details[4].value), "%s", hops);
    snprintf(details[5].value, sizeof(details[5].value), "%s", time);
    return details;
}

const char *why_not_sent(SendResult result)
{
    switch (result) {
    case SendResult::Queued:
    case SendResult::Empty: break;
    case SendResult::TooLong: return "Too long to send";
    case SendResult::TooSoon: return "Not more than once a minute";
    case SendResult::TooManyWaiting: return "Too many are waiting";
    case SendResult::RadioIsOff: return "The radio is off";
    case SendResult::NumberIsUsed: return "This was sent already";
    }
    return nullptr;
}

Reception reception_of(const Node &node)
{
    if (node.snr_db >= GOOD_SNR_DB) return Reception::Good;
    return node.snr_db >= FAIR_SNR_DB ? Reception::Fair : Reception::Weak;
}

}   // namespace mesh
