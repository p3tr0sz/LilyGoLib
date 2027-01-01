#include "answers.h"

#include "phone_settings.h"

namespace mesh_phone {

/* The fields of an admin message that hold an answer. */
namespace admin_answer {
constexpr uint32_t CHANNEL = 2, OWNER = 4, CONFIG = 6, MODULE_CONFIG = 8, METADATA = 13;
}

void Answers::add(const Answer &answer)
{
    if (room() == 0) return;
    answers_[(first_ + count_++) % MOST] = answer;
}

static size_t say_asked(const Answer &answer, PhoneVoice &voice, uint8_t *to)
{
    const mesh::MeshSession &node = voice.node();
    uint8_t bytes[200];
    const Buffer part = { bytes, sizeof(bytes) };
    const auto say = [&](uint32_t kind, size_t size) {
        return voice.say_admin(answer.packet_id, kind, { reinterpret_cast<const char *>(bytes), size }, to);
    };
    switch (answer.about) {
    case About::Owner: return say(admin_answer::OWNER, mesh::write_own_node_info(node.number(), node.names(), bytes, sizeof(bytes)));
    case About::Metadata: return say(admin_answer::METADATA, write_metadata(part));
    case About::Channel: return say(admin_answer::CHANNEL, write_channel(answer.value, channel_at(node, answer.value), part));
    case About::Config: return say(admin_answer::CONFIG, write_config(answer.value, node.plan(), part));
    case About::ModuleConfig: return say(admin_answer::MODULE_CONFIG, write_module_config(answer.value, part));
    default: return 0;
    }
}

static size_t say_unasked(const Answer &answer, PhoneVoice &voice, uint8_t *to)
{
    const mesh::Node *const node = voice.node().nodes().find(answer.value);
    switch (answer.about) {
    case About::Owner: return voice.say_own_node(to);
    case About::Node: return node ? voice.say_node(*node, to) : 0;
    case About::Channel: return voice.say_channel(answer.value, to);
    case About::Config: return voice.say_config(answer.value, to);
    case About::ModuleConfig: return voice.say_module_config(answer.value, to);
    default: return 0;
    }
}

static size_t say(const Answer &answer, PhoneVoice &voice, uint8_t *to)
{
    switch (answer.about) {
    case About::Taken: return voice.say_queue_status(answer.packet_id, true, to);
    case About::NotTaken: return voice.say_queue_status(answer.packet_id, false, to);
    case About::Outcome: return voice.say_outcome(answer.packet_id, static_cast<RoutingError>(answer.value), to);
    default: return answer.packet_id ? say_asked(answer, voice, to) : say_unasked(answer, voice, to);
    }
}

size_t Answers::next(PhoneVoice &voice, uint8_t *to)
{
    size_t size = 0;
    while (count_ && !size) {
        size = say(answers_[first_], voice, to);
        first_ = (first_ + 1) % MOST;
        count_--;
    }
    return size;
}

}   // namespace mesh_phone
