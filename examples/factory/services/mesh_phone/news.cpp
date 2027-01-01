#include "news.h"

namespace mesh_phone {

/* A node comes before its message, so that the app knows who wrote it. */
size_t News::next(PhoneVoice &voice, uint8_t *to)
{
    if (!(names_ == voice.node().names())) {
        names_ = voice.node().names();
        return voice.say_own_node(to);
    }
    if (const size_t size = next_node(voice, to)) return size;
    if (const size_t size = next_message(voice, to)) return size;
    return next_outcome(voice, to);
}

/* Who is ignored does not change when a node was heard, so all are told anew, and what they said. */
size_t News::next_node(PhoneVoice &voice, uint8_t *to)
{
    const mesh::MeshSession &node = voice.node();
    if (ignored_version_ != node.ignored_version()) {
        ignored_version_ = node.ignored_version();
        node_order_ = message_number_ = 0;
    }
    const mesh::Node *const other = node.nodes().first_after(node_order_);
    if (!other) return 0;
    node_order_ = other->order;
    return voice.say_node(*other, to);
}

/* What it wrote itself in this connection the phone has. Of the other texts of this watch it wants to know the fate too. */
size_t News::next_message(PhoneVoice &voice, uint8_t *to)
{
    const mesh::MeshSession &node = voice.node();
    while (const mesh::Message *const message = node.messages().first_after(message_number_)) {
        if (node.nodes().is_ignored(message->from)) continue;
        if (message->from == node.number()) {
            if (awaited_.has(message->id)) continue;
            awaited_.add(message->id);
        }
        return voice.say_text(*message, to);
    }
    return 0;
}

size_t News::next_outcome(PhoneVoice &voice, uint8_t *to)
{
    const uint32_t version = voice.node().messages_version();
    if (looked_at_version_ == version) return 0;
    if (const auto outcome = awaited_.next_outcome()) return voice.say_outcome(outcome->id, outcome->error, to);
    looked_at_version_ = version;
    return 0;
}

}   // namespace mesh_phone
