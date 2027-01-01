#include "admin_wishes.h"

#include "phone_settings.h"

#include <limits>

namespace mesh_phone {

/* The fields of an admin message. */
namespace wish_for {
constexpr uint32_t CHANNEL = 1, OWNER = 3, CONFIG = 5, MODULE_CONFIG = 7, METADATA = 12;
constexpr uint32_t NEW_OWNER = 32, NEW_CHANNEL = 33, NEW_CONFIG = 34, NEW_MODULE_CONFIG = 35;
constexpr uint32_t FAVOURITE = 39, NEW_TIME = 43, IGNORE = 47, LISTEN_TO = 48, BEGIN_CHANGES = 64, END_CHANGES = 65;
}

static constexpr uint64_t YEAR_2024 = 1704067200;       /* a clock before that was never set */

static RoutingError set_clock(uint64_t utc, PhoneClock &clock)
{
    if (utc < YEAR_2024 || utc > std::numeric_limits<uint32_t>::max()) return RoutingError::MakesNoSense;
    return clock.set(static_cast<uint32_t>(utc)) ? RoutingError::None : RoutingError::NotAllowed;
}

/* Names that could not be saved hold until the node ends, as on the watch. */
static RoutingError rename(std::string_view user, mesh::MeshSession &node)
{
    constexpr uint32_t LONG_NAME = 2, SHORT_NAME = 3;
    mesh::NodeNames names = node.names();           /* one that is missing stays */
    bool has_name = false;
    mesh::FieldReader fields(user);
    for (mesh::Field field; fields.next(field);) {
        has_name |= field.is(LONG_NAME, mesh::WireType::Bytes) || field.is(SHORT_NAME, mesh::WireType::Bytes);
        if (field.is(LONG_NAME, mesh::WireType::Bytes)) mesh::copy_readable(field.bytes, names.long_name, sizeof(names.long_name));
        if (field.is(SHORT_NAME, mesh::WireType::Bytes)) mesh::copy_readable(field.bytes, names.short_name, sizeof(names.short_name));
    }
    if (!has_name || !fields.was_sound()) return RoutingError::MakesNoSense;
    node.rename(names.long_name, names.short_name);
    return RoutingError::None;
}

static RoutingError error_of(mesh::Kept kept)
{
    switch (kept) {
    case mesh::Kept::Yes:
    case mesh::Kept::NotSaved: return RoutingError::None;
    case mesh::Kept::TooMany: return RoutingError::TooMany;
    case mesh::Kept::Unknown: break;
    }
    return RoutingError::MakesNoSense;
}

static RoutingError set_ignored(const AdminMessage &wish, mesh::MeshSession &node)
{
    if (wish.value > std::numeric_limits<uint32_t>::max()) return RoutingError::MakesNoSense;
    const mesh::NodeNumber number = static_cast<mesh::NodeNumber>(wish.value);
    if (!node.nodes().find(number)) return RoutingError::MakesNoSense;
    if (node.nodes().is_ignored(number) == (wish.kind == wish_for::IGNORE)) return RoutingError::None;
    return error_of(wish.kind == wish_for::IGNORE ? node.ignore_and_save_later(number) : node.listen_to_and_save_later(number));
}

/* The setting that a change is about. Nothing: it is none that the watch has. */
static std::optional<Answer> as_it_is(const AdminMessage &change)
{
    mesh::Field field;
    const bool has_field = mesh::FieldReader(change.bytes).next(field);
    if (change.kind == wish_for::NEW_CHANNEL) {
        const uint64_t place = has_field && field.is(1, mesh::WireType::Varint) ? field.value : 0;
        if (place < mesh::MOST_CHANNELS) return Answer{ About::Channel, 0, static_cast<uint32_t>(place) };
    }
    if (!has_field) return std::nullopt;
    if (change.kind == wish_for::NEW_CONFIG && field.number <= CONFIG_KINDS) return Answer{ About::Config, 0, field.number };
    if (change.kind == wish_for::NEW_MODULE_CONFIG && has_module_config(field.number)) return Answer{ About::ModuleConfig, 0, field.number };
    return std::nullopt;
}

/* What is asked for. Nothing: no question, or for something that the watch does not have. */
static std::optional<Answer> answer_to(uint32_t packet_id, const AdminMessage &question)
{
    const auto is_below = [&](uint64_t most) { return question.value < most; };
    const uint32_t value = static_cast<uint32_t>(question.value);
    switch (question.kind) {
    case wish_for::OWNER: return Answer{ About::Owner, packet_id, 0 };
    case wish_for::METADATA: return Answer{ About::Metadata, packet_id, 0 };
    case wish_for::CHANNEL:             /* counted from 1, as 0 cannot be told from nothing */
        if (value >= 1 && is_below(mesh::MOST_CHANNELS + 1)) return Answer{ About::Channel, packet_id, value - 1 };
        break;
    case wish_for::CONFIG:              /* counted from 0, while the answers are from 1 on */
        if (is_below(CONFIG_KINDS)) return Answer{ About::Config, packet_id, value + 1 };
        break;
    case wish_for::MODULE_CONFIG:
        if (is_below(MODULE_KINDS) && has_module_config(value + 1)) return Answer{ About::ModuleConfig, packet_id, value + 1 };
        break;
    default: break;
    }
    return std::nullopt;
}

static RoutingError change(const AdminMessage &wish, mesh::MeshSession &node, PhoneClock &clock)
{
    switch (wish.kind) {
    case wish_for::NEW_TIME: return set_clock(wish.value, clock);
    case wish_for::NEW_OWNER: return rename(wish.bytes, node);
    case wish_for::IGNORE:
    case wish_for::LISTEN_TO: return set_ignored(wish, node);
    case wish_for::BEGIN_CHANGES:       /* each change between them is answered by itself */
    case wish_for::END_CHANGES: return RoutingError::None;
    default: return RoutingError::NotAllowed;
    }
}

void fulfil(uint32_t packet_id, const AdminMessage &wish, mesh::MeshSession &node, PhoneClock &clock, Answers &answers)
{
    if (const auto answer = packet_id ? answer_to(packet_id, wish) : std::nullopt) return answers.add(*answer);
    const RoutingError error = change(wish, node, clock);
    answers.add({ About::Outcome, packet_id, static_cast<uint32_t>(error) });
    if (wish.kind == wish_for::NEW_OWNER) answers.add({ About::Owner, 0, 0 });      /* they may have been cut */
    if (error == RoutingError::None) return;
    if (wish.kind == wish_for::IGNORE || wish.kind == wish_for::FAVOURITE) answers.add({ About::Node, 0, static_cast<uint32_t>(wish.value) });
    if (const auto setting = as_it_is(wish)) answers.add(*setting);
}

}   // namespace mesh_phone
