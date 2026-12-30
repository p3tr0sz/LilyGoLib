/**
 * @file  conversation.h
 * @brief The last messages on the channel, those of this watch among them. When it is full, the oldest goes.
 */
#pragma once

#include "node.h"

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
    char text[240];                         /* more than any packet has room for */
};

class Conversation {
public:
    static constexpr size_t MOST = 40;

    /* `places`: MOST of them. They outlive the conversation. */
    explicit Conversation(Message *places) : places_(places) {}

    /* The text is made safe to show. */
    void add(const Message &message);
    static Message message(NodeNumber from, uint32_t id, int64_t at, Delivery delivery, std::string_view text);

    /* Of a message of `from`. false: it is not here any more, or that is no news. */
    bool delivered(NodeNumber from, uint32_t id, Delivery delivery);

    /* nullptr: it is not here any more. */
    const Message *find(NodeNumber from, uint32_t id) const;

    size_t count() const { return count_; }
    const Message &newest(size_t index) const;      /* 0: the last one. index < count() */

private:
    Message *places_;
    size_t next_ = 0, count_ = 0;
};

}   // namespace mesh
