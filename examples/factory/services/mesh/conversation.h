/**
 * @file  conversation.h
 * @brief The last messages of all channels, those of this watch among them. When it is full, the oldest goes.
 */
#pragma once

#include "channel.h"
#include "node.h"
#include "why_not_sent.h"

#include <cstddef>
#include <string_view>

namespace mesh {

constexpr size_t LONGEST_TEXT = 200;        /* bytes that can be typed, as in the phone app */

enum class Delivery : uint8_t {
    Heard,              /* from another node */
    Waiting,            /* ours, not on air yet */
    Sent,               /* on air; nobody confirms that it was heard */
    PassedOn,           /* another node repeated it, so at least that one heard it */
    NotSent,
    HeardAlone,         /* from another node, to this watch alone */
};

/* From another node. */
constexpr bool is_heard(Delivery delivery) { return delivery == Delivery::Heard || delivery == Delivery::HeardAlone; }

struct Message {
    NodeNumber from;
    uint32_t id;
    int64_t at;                             /* in seconds of the time of day. 0: the watch did not know the time */
    Delivery delivery;
    ChannelNumber channel;
    bool is_new;                            /* from another node, and nobody has seen it on the page of its channel */
    char text[240];                         /* more than any packet has room for */
    WhyNotSent why_not_sent;                /* of NotSent; is not kept over a restart */
};

/* Whether the message says that, as far as it can be shown. */
bool says(const Message &message, std::string_view text);

class Conversation {
public:
    static constexpr size_t MOST = 40;

    /* `places`: MOST of them. They outlive the conversation. */
    explicit Conversation(Message *places) : places_(places) {}

    void add(const Message &message);

    /* The text is made safe to show. One from another node is new. */
    static Message message(ChannelNumber channel, NodeNumber from, uint32_t id, int64_t at, Delivery delivery, std::string_view text);

    /* Of a message of `from`. false: it is not here any more, or that is no news. */
    bool delivered(NodeNumber from, uint32_t id, Delivery delivery, WhyNotSent why_not = WhyNotSent::Unknown);

    /* It is sent once more, so what became of it before counts no longer. false: it is not here any more. */
    bool waits_again(NodeNumber from, uint32_t id);

    /* All of that channel. false: none was new. */
    bool mark_read(ChannelNumber channel);

    /* nullptr: it is not here any more. */
    const Message *find(NodeNumber from, uint32_t id) const;

    size_t count() const { return count_; }
    const Message &newest(size_t index) const;      /* 0: the last one. index < count() */

    /* How many there ever were. The last one has this number, so whoever remembers it knows which ones came since. */
    uint32_t last_number() const { return last_number_; }
    const Message *first_after(uint32_t &number) const;     /* and moves `number` to it. nullptr: there is none */

private:
    Message *places_;
    size_t next_ = 0, count_ = 0;
    uint32_t last_number_ = 0;
};

}   // namespace mesh
