#include "mesh_session.h"

#include "confirmation.h"
#include "node_info.h"

#include <new>

namespace mesh {

static constexpr size_t LONGEST_NODE_INFO = 100;
static constexpr int MOST_EVENTS_A_TICK = 4;

static LoraSettings settings_of(const RadioPlan &plan)
{
    return { plan.frequency_khz, plan.modem.bandwidth_khz, plan.modem.spreading_factor, plan.modem.coding_rate,
             plan.modem.preamble_symbols, plan.modem.sync_word, plan.region.most_power_dbm };
}

static std::string_view view_of(const uint8_t *bytes, size_t size)
{
    return { reinterpret_cast<const char *>(bytes), size };
}

MeshSession::MeshSession(const MeshParts &parts)
    : parts_(parts), number_(node_number(parts.mac)), settings_{ names_from("", "", number_), Presence::Announced, Listening::WhileOpen },
      history_(parts.memory, parts.history_file, parts.now), use_(kept_radio_use(parts.kept)), lost_history_(parts.kept),
      transmitter_(parts.radio, plan_, use_.duty_cycle, parts.now, parts.random)
{
}

MeshSession::~MeshSession()
{
    parts_.radio.stop();
    history_.save_now();
}

/* When there are some that cannot be read, the watch may have been silent, so it is until a person says something else, also when the
 * app is opened again. */
void MeshSession::load_settings()
{
    settings_.presence = Presence::Silent;
    try {
        std::string text;
        if (parts_.settings_file.read(text)) {
            settings_ = settings_in_text(text, number_);
            can_save_settings_ = true;
        } else if (!parts_.settings_file.exists()) {
            settings_.presence = Presence::Announced;
            can_save_settings_ = true;
        } else {
            can_save_settings_ = parts_.settings_file.set_aside();
            save_settings();
        }
    } catch (const std::bad_alloc &) {
    }
}

bool MeshSession::save_settings()
{
    if (!can_save_settings_) return false;
    try {
        return parts_.settings_file.write(settings_text(settings_));
    } catch (const std::bad_alloc &) {
        return false;
    }
}

void MeshSession::open()
{
    load_settings();
    knows_listening_ = can_save_settings_;
    if (!history_.load() && history_.is_known()) lost_history_.happened();
    start_radio();
    nodes_version_++;
    messages_version_++;
}

bool MeshSession::start_radio()
{
    problem_ = parts_.radio.start(settings_of(plan_)) ? std::nullopt : std::optional(RadioState::Refused);
    return !problem_;
}

void MeshSession::tick()
{
    history_.tick();
    tick_radio();
}

void MeshSession::tick_radio()
{
    if (problem_) return;
    const bool was_on_air = transmitter_.is_on_air();
    for (int i = 0; i < MOST_EVENTS_A_TICK; i++) {
        const LoraEvent event = parts_.radio.poll(heard_);
        if (event == LoraEvent::Nothing) break;
        if (event == LoraEvent::Heard) heard(heard_);
        if (event == LoraEvent::Broken) return radio_is_broken();
        done(transmitter_.radio_said(event));
    }
    if (name_.is_due() && unasked_.may_say_name()) {
        if (const auto id = say_name(EVERYBODY, false)) name_.waits_as(*id);
    }
    done(transmitter_.tick());
    if (was_on_air != transmitter_.is_on_air()) keep_radio_use(parts_.kept, use_);
}

RadioState MeshSession::radio_state() const
{
    if (problem_) return *problem_;
    if (transmitter_.is_idle()) return presence() == Presence::Silent ? RadioState::Silent : RadioState::Listening;
    if (transmitter_.is_on_air()) return RadioState::OnAir;
    return transmitter_.has_used_its_time() ? RadioState::HasUsedItsTime : RadioState::WaitingToSend;
}

void MeshSession::radio_is_broken()
{
    problem_ = RadioState::Broken;
    while (!transmitter_.is_idle()) done(transmitter_.give_up_one());
}

/* ---- sending ---- */

/* The number of the packet, nothing when it is not sent. */
std::optional<uint32_t> MeshSession::send(NodeNumber to, const DataMessage &data, uint8_t hops)
{
    const uint32_t id = ids_.next(parts_.random());
    return send_as(id, to, data, hops, PUBLIC_CHANNEL) ? std::optional(id) : std::nullopt;
}

bool MeshSession::send_as(uint32_t id, NodeNumber to, const DataMessage &data, uint8_t hops, ChannelNumber channel)
{
    OutgoingPacket packet;
    packet.id = id;
    PacketHeader header = {};
    header.to = to;
    header.from = number_;
    header.id = id;
    header.hop_limit = header.hop_start = hops;
    header.relayed_by = relay_byte(number_);
    packet.length = seal(channels_[channel], header, data, packet.bytes.data());
    return packet.length && transmitter_.add(packet);
}

SendResult MeshSession::send_text(ChannelNumber channel, std::string_view text)
{
    const SendResult problem = why_not_to_send(text);
    return problem == SendResult::Queued ? queue_text(ids_.next(parts_.random()), channel, text) : problem;
}

/* A repeated packet would be dropped by everybody who has heard the first one. */
SendResult MeshSession::send_text_as(uint32_t id, ChannelNumber channel, std::string_view text)
{
    if (is_used(id)) return SendResult::NumberIsUsed;
    const SendResult problem = why_not_to_send(text);
    const SendResult result = problem == SendResult::Queued ? queue_text(id, channel, text) : problem;
    if (result == SendResult::Queued) ids_.use(id);
    return result;
}

SendResult MeshSession::send_again(uint32_t id, std::string_view text)
{
    const Message *const message = history_.messages.find(number_, id);
    if (!message || (message->delivery != Delivery::NotSent && message->delivery != Delivery::Sent)) return SendResult::NumberIsUsed;
    if (!says(*message, text)) return SendResult::NumberIsUsed;
    if (const SendResult problem = why_not_to_send(text); problem != SendResult::Queued) return problem;
    const DataMessage data = { static_cast<uint32_t>(Port::Text), text, false, 0 };
    if (!send_as(id, EVERYBODY, data, USUAL_HOPS, message->channel)) return SendResult::TooManyWaiting;
    history_.messages.waits_again(number_, id);
    history_.message_changed();
    messages_version_++;
    return SendResult::Queued;
}

/* Queued: nothing speaks against it. */
SendResult MeshSession::why_not_to_send(std::string_view text) const
{
    if (problem_) return SendResult::RadioIsOff;
    if (text.find_first_not_of(' ') == std::string_view::npos) return SendResult::Empty;
    return text.size() > LONGEST_TEXT ? SendResult::TooLong : SendResult::Queued;
}

SendResult MeshSession::queue_text(uint32_t id, ChannelNumber channel, std::string_view text)
{
    if (!send_as(id, EVERYBODY, { static_cast<uint32_t>(Port::Text), text, false, 0 }, USUAL_HOPS, channel)) return SendResult::TooManyWaiting;
    history_.messages.add(Conversation::message(channel, number_, id, parts_.time_of_day().value_or(0), Delivery::Waiting, text));
    history_.message_changed();
    messages_version_++;
    return SendResult::Queued;
}

void MeshSession::done(const std::optional<Finished> &finished)
{
    if (!finished) return;
    name_.done(finished->id, finished->was_sent);
    keep_radio_use(parts_.kept, use_);
    delivered(finished->id, finished->was_sent ? Delivery::Sent : Delivery::NotSent, finished->why_not);
}

void MeshSession::delivered(uint32_t id, Delivery delivery, WhyNotSent why_not)
{
    if (!history_.messages.delivered(number_, id, delivery, why_not)) return;
    history_.message_changed();
    messages_version_++;
}

/* ---- the name of this watch ---- */

bool MeshSession::rename(const char *long_name, const char *short_name)
{
    const NodeNames wanted = names_from(long_name, short_name, number_);
    if (wanted == settings_.names) return true;
    settings_.names = wanted;
    name_.changed();
    keep_radio_use(parts_.kept, use_);
    messages_version_++;
    return save_settings();
}

bool MeshSession::set_presence(Presence presence)
{
    settings_.presence = presence;
    if (presence == Presence::Silent) {
        name_.forget_who_asked();
        done(unasked_.drop());
    }
    return save_settings();
}

bool MeshSession::set_listening(Listening listening)
{
    settings_.listening = listening;
    knows_listening_ = true;
    return save_settings();
}

std::optional<Listening> MeshSession::known_listening() const
{
    return knows_listening_ ? std::optional(settings_.listening) : std::nullopt;
}

NodeNames MeshSession::names_of(NodeNumber number) const
{
    if (number == number_) return names();
    const Node *const node = history_.nodes.find(number);
    return node ? node->names : names_by_number(number);
}

std::optional<uint32_t> MeshSession::send_name(NodeNumber to, bool asks_for_theirs)
{
    uint8_t info[LONGEST_NODE_INFO];
    const size_t size = write_own_node_info(number_, names(), info, sizeof(info));
    return send(to, { static_cast<uint32_t>(Port::NodeInfo), view_of(info, size), asks_for_theirs, 0 });
}

/* By itself: whoever calls has asked unasked_ whether it may. */
std::optional<uint32_t> MeshSession::say_name(NodeNumber to, bool asks_for_theirs)
{
    const std::optional<uint32_t> id = send_name(to, asks_for_theirs);
    if (id) unasked_.said(*id, to);
    return id;
}

/* A name that waits already goes out as well: it is dropped only by its own rules. */
SendResult MeshSession::announce()
{
    if (problem_) return SendResult::RadioIsOff;
    if (announced_at_ms_ && parts_.now() - *announced_at_ms_ < ANNOUNCED_EVERY_MS) return SendResult::TooSoon;
    const std::optional<uint32_t> id = send_name(EVERYBODY, true);
    if (!id) return SendResult::TooManyWaiting;
    announced_at_ms_ = parts_.now();
    name_.waits_as(*id);
    return SendResult::Queued;
}

/* ---- who is ignored ---- */

void MeshSession::who_is_ignored_changed()
{
    history_.node_changed();
    history_.message_changed();         /* so that it is saved within a minute */
    nodes_version_++;
    messages_version_++;
    ignored_version_++;
}

Kept MeshSession::saved_now(Kept kept)
{
    return kept == Kept::Yes && !history_.save_now() ? Kept::NotSaved : kept;
}

/* What the watch wanted to answer it and has not begun yet is dropped too. */
Kept MeshSession::ignore_and_save_later(NodeNumber number)
{
    if (!nodes().find(number)) return Kept::Unknown;
    if (!history_.nodes.ignore(number)) return Kept::TooMany;
    done(unasked_.drop_for(number));
    who_is_ignored_changed();
    return Kept::Yes;
}

Kept MeshSession::listen_to_and_save_later(NodeNumber number)
{
    history_.nodes.listen_to(number);
    who_is_ignored_changed();
    return Kept::Yes;
}

Kept MeshSession::ignore(NodeNumber number) { return saved_now(ignore_and_save_later(number)); }
Kept MeshSession::listen_to(NodeNumber number) { return saved_now(listen_to_and_save_later(number)); }

/* ---- what others say ---- */

void MeshSession::mark_read(ChannelNumber channel)
{
    if (!history_.messages.mark_read(channel)) return;
    history_.message_changed();
    messages_version_++;
}

void MeshSession::heard(LoraPacket &packet)
{
    const std::optional<PacketHeader> header = read_header(packet.bytes.data(), packet.length);
    if (!header) return;
    if (header->from == number_) return delivered(header->id, Delivery::PassedOn);
    if (history_.nodes.is_ignored(header->from)) return;
    const std::optional<ChannelPacket> opened = open_packet(channels_[PUBLIC_CHANNEL], packet.bytes.data(), packet.length);
    if (!opened) return;
    const bool is_new = seen_.is_new(header->from, header->id);
    if (wants_confirmation(*opened, number_)) {
        if (is_new) confirm(*opened, hops_back(*opened, USUAL_HOPS));
        else if (hops_of(*opened) == 0) confirm(*opened, 0);
    }
    if (!is_new) return;
    remember_node(*opened, packet);
    read(*opened);
}

void MeshSession::remember_node(const ChannelPacket &packet, const LoraPacket &signal)
{
    Node &node = history_.nodes.heard(packet.header.from);
    node.rssi_dbm = signal.rssi_dbm;
    node.snr_db = signal.snr_db;
    node.hops = hops_of(packet);
    node.heard_at = parts_.time_of_day().value_or(0);
    history_.node_changed();
    nodes_version_++;
}

/* When its sender says it again, the confirmation was lost, or there was no time for it. A copy that others pass on is no sign of
 * that. */
void MeshSession::confirm(const ChannelPacket &packet, uint8_t hops)
{
    if (!unasked_.may_confirm()) return;
    const auto id = send(packet.header.from, confirmation_of(packet.header.id), hops);
    if (id) unasked_.said(*id, packet.header.from);
}

void MeshSession::read(const ChannelPacket &packet)
{
    if (packet.data.port == static_cast<uint32_t>(Port::NodeInfo)) read_names(packet);
    if (packet.data.port == static_cast<uint32_t>(Port::Text)) read_text(packet);
}

/* Not a reaction, which is only a sign for another message. A copy may come long after seen_ has forgotten it. */
void MeshSession::read_text(const ChannelPacket &packet)
{
    const PacketHeader &header = packet.header;
    if (!is_for_us(header) || packet.data.payload.empty() || packet.data.emoji) return;
    if (history_.messages.find(header.from, header.id)) return;
    history_.messages.add(Conversation::message(PUBLIC_CHANNEL, header.from, header.id, parts_.time_of_day().value_or(0),
                                                header.to == EVERYBODY ? Delivery::Heard : Delivery::HeardAlone,
                                                packet.data.payload));
    history_.message_changed();
    messages_version_++;
    if (parts_.new_texts) parts_.new_texts->heard(messages().newest(0), names_of(header.from));
    Node &node = history_.nodes.heard(header.from);
    if (!node.has_said_names && unasked_.may_ask_for_names(node) && say_name(node.number, true)) unasked_.asked_for_names(node);
}

/* Also when it was said to somebody else. */
void MeshSession::read_names(const ChannelPacket &packet)
{
    const std::optional<NodeNames> names = read_node_info(packet.data.payload, packet.header.from);
    if (!names) return;
    Node &node = history_.nodes.heard(packet.header.from);
    node.names = *names;
    node.has_said_names = true;
    messages_version_++;                /* the messages show the names too */
    if (packet.data.wants_response && is_for_us(packet.header) && presence() == Presence::Announced) name_.was_asked_for();
}

}   // namespace mesh
