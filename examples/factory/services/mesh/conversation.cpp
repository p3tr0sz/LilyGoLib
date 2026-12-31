#include "conversation.h"

#include "readable_text.h"

#include <algorithm>
#include <utility>

namespace mesh {

Message Conversation::message(ChannelNumber channel, NodeNumber from, uint32_t id, int64_t at, Delivery delivery, std::string_view text)
{
    Message message = { from, id, at, delivery, channel, is_heard(delivery), {} };
    copy_readable(text, message.text, sizeof(message.text));
    return message;
}

void Conversation::add(const Message &message)
{
    places_[next_] = message;
    next_ = (next_ + 1) % MOST;
    count_ = std::min(count_ + 1, MOST);
}

const Message &Conversation::newest(size_t index) const
{
    return places_[(next_ + MOST - 1 - index) % MOST];
}

/* The news may come in any order: a repetition is heard before the radio says that it has sent, or although it never does. */
static bool is_news(Delivery known, Delivery news)
{
    switch (known) {
    case Delivery::Waiting: return news != Delivery::Waiting && !is_heard(news);
    case Delivery::Sent:
    case Delivery::NotSent: return news == Delivery::PassedOn;
    case Delivery::PassedOn:
    case Delivery::Heard:
    case Delivery::HeardAlone: break;
    }
    return false;
}

const Message *Conversation::find(NodeNumber from, uint32_t id) const
{
    for (size_t i = 0; i < count_; i++) {
        if (newest(i).from == from && newest(i).id == id) return &newest(i);
    }
    return nullptr;
}

bool Conversation::delivered(NodeNumber from, uint32_t id, Delivery delivery)
{
    Message *const message = const_cast<Message *>(find(from, id));
    if (!message || !is_news(message->delivery, delivery)) return false;
    message->delivery = delivery;
    return true;
}

bool Conversation::mark_read(ChannelNumber channel)
{
    bool was_new = false;
    for (size_t i = 0; i < count_; i++) {
        if (places_[i].channel == channel) was_new |= std::exchange(places_[i].is_new, false);
    }
    return was_new;
}

}   // namespace mesh
