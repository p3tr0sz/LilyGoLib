/**
 * @file  news.h
 * @brief What a connected phone has not been told yet: nodes that were heard, messages, what became of a text, and what a person changed
 *        on the watch.
 *
 * It holds a place in the lists of the node, not copies. A phone that connects gets all messages that are left, because nobody knows
 * which ones arrived before; the app drops those it has. The same when a person changes who is ignored: what such a node said before is
 * shown again.
 */
#pragma once

#include "awaited_texts.h"
#include "phone_voice.h"

namespace mesh_phone {

class News {
public:
    News(const mesh::MeshSession &node, AwaitedTexts &awaited)
        : awaited_(awaited), names_(node.names()), ignored_version_(node.ignored_version()) {}

    void nodes_were_told(uint32_t up_to_order) { node_order_ = up_to_order; }
    size_t next(PhoneVoice &voice, uint8_t *to);            /* 0: there is none */

private:
    size_t next_node(PhoneVoice &voice, uint8_t *to);
    size_t next_message(PhoneVoice &voice, uint8_t *to);
    size_t next_outcome(PhoneVoice &voice, uint8_t *to);

    AwaitedTexts &awaited_;
    mesh::NodeNames names_;
    uint32_t ignored_version_;
    uint32_t node_order_ = 0, message_number_ = 0;
    std::optional<uint32_t> looked_at_version_;     /* of the messages, for outcomes */
};

}   // namespace mesh_phone
