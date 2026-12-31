#include "channel_messages.h"

#include <algorithm>

namespace mesh {

size_t shown_messages(ChannelNumber channel, const History &history, ShownMessages &shown)
{
    size_t count = 0;
    for (size_t i = 0; i < history.messages.count(); i++) {
        const Message &message = history.messages.newest(i);
        if (message.channel == channel && !history.nodes.is_ignored(message.from)) shown[count++] = &message;
    }
    return count;
}

size_t new_messages(ChannelNumber channel, const History &history)
{
    ShownMessages shown;
    const size_t count = shown_messages(channel, history, shown);
    return std::count_if(shown.begin(), shown.begin() + count, [](const Message *message) { return message->is_new; });
}

}   // namespace mesh
