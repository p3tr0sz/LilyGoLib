#include "everything.h"

#include "phone_settings.h"

namespace mesh_phone {

/* Nodes that are heard from now on are news: otherwise a busy mesh would never let it end. */
void Everything::begin(uint32_t config_id, const mesh::MeshSession &node)
{
    config_id_ = config_id;
    nodes_told_up_to_.reset();
    last_order_ = node.nodes().last_order();
    go_to(config_id == ONLY_NODES ? Step::OwnNode : Step::MyInfo);
}

void Everything::go_to(Step step)
{
    step_ = step;
    place_ = 0;
}

/* A step that has nothing more to say goes over to the next one. */
size_t Everything::next(PhoneVoice &voice, uint8_t *to)
{
    size_t size = 0;
    while (is_going_on() && !size) size = say_step(voice, to);
    return size;
}

size_t Everything::say_step(PhoneVoice &voice, uint8_t *to)
{
    switch (step_) {
    case Step::Nothing: return 0;
    case Step::MyInfo:
        go_to(Step::OwnNode);
        return voice.say_my_info(to);
    case Step::OwnNode:
        go_to(config_id_ == ONLY_NODES ? Step::Nodes : Step::Metadata);
        return voice.say_own_node(to);
    case Step::Metadata:
        go_to(Step::Channels);
        return voice.say_metadata(to);
    case Step::Channels:
        if (place_ < mesh::MOST_CHANNELS) return voice.say_channel(place_++, to);
        go_to(Step::Configs);
        return 0;
    case Step::Configs:
        if (place_ < CONFIG_KINDS) return voice.say_config(++place_, to);
        go_to(Step::ModuleConfigs);
        return 0;
    case Step::ModuleConfigs:
        if (place_ < MODULE_KINDS) return has_module_config(++place_) ? voice.say_module_config(place_, to) : 0;
        go_to(config_id_ == ONLY_SETTINGS ? Step::End : Step::Nodes);
        return 0;
    case Step::Nodes: {
        const mesh::Node *const node = voice.node().nodes().first_after(place_);
        if (node && node->order <= last_order_) {
            place_ = node->order;
            return voice.say_node(*node, to);
        }
        go_to(Step::End);
        return 0;
    }
    case Step::End: return end(voice, to);
    }
    return 0;
}

size_t Everything::end(PhoneVoice &voice, uint8_t *to)
{
    go_to(Step::Nothing);
    has_told_settings_ |= config_id_ != ONLY_NODES;
    if (config_id_ != ONLY_SETTINGS) nodes_told_up_to_ = last_order_;
    return voice.say_all_was_said(config_id_, to);
}

}   // namespace mesh_phone
