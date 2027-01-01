#include "phone_session.h"

namespace mesh_phone {

PhoneSession::PhoneSession(const PhoneParts &parts)
    : parts_(parts), voice_(parts.node, parts.clock), awaited_(parts.node), news_(parts.node, awaited_)
{
}

/* ---- what the phone writes ---- */

void PhoneSession::take(std::string_view message)
{
    const std::optional<FromPhone> read = read_from_phone(message);
    if (!read) return;
    switch (read->wish) {
    case Wish::Unknown: break;
    case Wish::Packet: take_packet(read->packet); break;
    case Wish::Everything: everything_.begin(read->config_id, parts_.node); break;
    case Wish::Heartbeat: answers_.add({ About::Taken, 0, 0 }); break;
    case Wish::Goodbye: has_ended_ = true; break;
    }
}

void PhoneSession::take_packet(const PhonePacket &packet)
{
    const bool is_for_this_node = packet.to == parts_.node.number() || packet.to == 0;
    if (packet.data && packet.data->port == ADMIN_PORT && is_for_this_node) {
        const std::optional<AdminMessage> wish = read_admin(packet.data->payload);
        if (wish) return fulfil(packet.id, *wish, parts_.node, parts_.clock, answers_);
    }
    const std::optional<RoutingError> error = take_text(packet);
    answers_.add({ error.value_or(RoutingError::None) == RoutingError::None ? About::Taken : About::NotTaken, packet.id, 0 });
    if (!error) return;
    answers_.add({ About::Outcome, packet.id, static_cast<uint32_t>(*error) });
}

/* Nothing: it is on its way, and its fate comes later. A position and questions to other nodes are not sent: nobody has allowed it on
 * the watch. A reaction would arrive as a text of its own. That a text answers another one is not sent: the watch does not know that. */
std::optional<RoutingError> PhoneSession::take_text(const PhonePacket &packet)
{
    if (!packet.data) return RoutingError::MakesNoSense;
    if (packet.data->port != static_cast<uint32_t>(mesh::Port::Text)) return RoutingError::NotAllowed;
    if (packet.to != mesh::EVERYBODY || packet.data->emoji) return RoutingError::NotAllowed;
    if (!channel_at(parts_.node, packet.channel)) return RoutingError::NoSuchChannel;
    return send(packet);
}

/* The app repeats a text with the number it had. What it is told at once is not told again. */
std::optional<RoutingError> PhoneSession::send(const PhonePacket &packet)
{
    mesh::MeshSession &node = parts_.node;
    const mesh::Message *const known = node.messages().find(node.number(), packet.id);
    if (known && !mesh::says(*known, packet.data->payload)) return RoutingError::MakesNoSense;
    const std::optional<RoutingError> answer = queue(packet, known);
    if (known || !answer) awaited_.add(packet.id);
    if (answer) awaited_.was_answered(packet.id);
    return answer;
}

std::optional<RoutingError> PhoneSession::queue(const PhonePacket &packet, const mesh::Message *known)
{
    mesh::MeshSession &node = parts_.node;
    if (known && known->delivery == mesh::Delivery::PassedOn) return RoutingError::None;
    if (!known || known->delivery != mesh::Delivery::Waiting) {
        switch (known ? node.send_again(packet.id, packet.data->payload)
                      : node.send_text_as(packet.id, static_cast<mesh::ChannelNumber>(packet.channel), packet.data->payload)) {
        case mesh::SendResult::Queued: break;
        case mesh::SendResult::TooLong: return RoutingError::TooLong;
        case mesh::SendResult::RadioIsOff: return RoutingError::NoRadio;
        case mesh::SendResult::TooSoon:
        case mesh::SendResult::TooManyWaiting: return RoutingError::TooMany;
        case mesh::SendResult::Empty:
        case mesh::SendResult::NumberIsUsed: return RoutingError::MakesNoSense;
        }
    }
    return std::nullopt;
}

/* ---- what the phone reads ---- */

size_t PhoneSession::next(uint8_t *to)
{
    if (const size_t size = answers_.next(voice_, to)) return size;
    if (everything_.is_going_on()) {
        const size_t size = everything_.next(voice_, to);
        if (everything_.is_going_on()) return size;
        if (everything_.has_told_settings() && !settings_told_at_ms_) settings_told_at_ms_ = parts_.now();
        if (const auto order = everything_.nodes_told_up_to()) {
            knows_nodes_ = true;
            news_.nodes_were_told(*order);
        }
        return size;
    }
    return is_time_for_news() ? news_.next(voice_, to) : 0;
}

bool PhoneSession::is_time_for_news() const
{
    if (knows_nodes_) return true;
    return settings_told_at_ms_ && parts_.now() - *settings_told_at_ms_ >= WAITS_FOR_NODES_MS;
}

}   // namespace mesh_phone
