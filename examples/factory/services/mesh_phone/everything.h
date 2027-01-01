/**
 * @file  everything.h
 * @brief What a phone is told when it connects: the settings, then the nodes, or one of both, in the order the app expects.
 */
#pragma once

#include "phone_voice.h"

namespace mesh_phone {

/* The numbers the app uses for a part of it. Any other one means all. */
inline constexpr uint32_t ONLY_SETTINGS = 69420, ONLY_NODES = 69421;

class Everything {
public:
    /* From the start, also in the midst of it: what was asked for before is then not finished and its number not said. The app waits
     * for the end before it asks for more. */
    void begin(uint32_t config_id, const mesh::MeshSession &node);
    bool is_going_on() const { return step_ != Step::Nothing; }
    size_t next(PhoneVoice &voice, uint8_t *to);                            /* while it goes on */

    bool has_told_settings() const { return has_told_settings_; }           /* once at least */
    /* By what was asked for last: the Node::order up to which they were. Nothing: it had no nodes, or is not at its end. */
    std::optional<uint32_t> nodes_told_up_to() const { return nodes_told_up_to_; }

private:
    enum class Step : uint8_t { Nothing, MyInfo, OwnNode, Metadata, Channels, Configs, ModuleConfigs, Nodes, End };

    void go_to(Step step);
    size_t say_step(PhoneVoice &voice, uint8_t *to);
    size_t end(PhoneVoice &voice, uint8_t *to);

    Step step_ = Step::Nothing;
    uint32_t place_ = 0;                /* in the channels or settings, or the order of the last node */
    uint32_t config_id_ = 0, last_order_ = 0;
    bool has_told_settings_ = false;
    std::optional<uint32_t> nodes_told_up_to_;
};

}   // namespace mesh_phone
