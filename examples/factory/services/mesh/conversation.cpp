#include "conversation.h"

#include "readable_text.h"

#include <algorithm>
#include <utility>

namespace mesh {

Message Conversation::message(ChannelNumber channel, NodeNumber from, uint32_t id, int64_t at, Delivery delivery, std::string_view text)
{
    Message message = { from, id, at, delivery, channel, is_heard(delivery), {}, WhyNotSent::Unknown };
    copy_readable(text, message.text, sizeof(message.text));
    return message;
}

bool says(const Message &message, std::string_view text)
{
    char shown[sizeof(message.text)];
    copy_readable(text, shown, sizeof(shown));
    return std::string_view(shown) == message.text;
}

void Conversation::add(const Message &message)
{
    places_[next_] = message;
    next_ = (next_ + 1) % MOST;
    count_ = std::min(count_ + 1, MOST);
    last_number_++;
}

/* Those that fell out meanwhile are left out. */
const Message *Conversation::first_after(uint32_t &number) const
{
    const uint32_t missing = last_number_ - number;
    if (missing == 0) return nullptr;
    const size_t index = std::min<size_t>(missing, count_) - 1;
    number = last_number_ - static_cast<uint32_t>(index);
    return &newest(index);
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

bool Conversation::delivered(NodeNumber from, uint32_t id, Delivery delivery, WhyNotSent why_not)
{
    Message *const message = const_cast<Message *>(find(from, id));
    if (!message || !is_news(message->delivery, delivery)) return false;
    message->delivery = delivery;
    message->why_not_sent = why_not;
    return true;
}

bool Conversation::waits_again(NodeNumber from, uint32_t id)
{
    Message *const message = const_cast<Message *>(find(from, id));
    if (message) message->delivery = Delivery::Waiting;
    return message != nullptr;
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
