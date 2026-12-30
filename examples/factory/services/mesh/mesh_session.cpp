#include "mesh_session.h"

#include "confirmation.h"
#include "node_info.h"

#include <algorithm>
#include <new>

namespace mesh {

static constexpr uint32_t PARTS_BEFORE_CONFIRMING = 4;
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
      history_(parts.memory, parts.history_file, parts.now), use_(kept_radio_use(parts.kept)),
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
    if (!history_.load() && history_.is_known()) {
        use_.has_lost_history = true;
        keep_radio_use(parts_.kept, use_);
    }
    start_radio();
    nodes_version_++;
    messages_version_++;
}

bool MeshSession::start_radio()
{
    problem_ = parts_.radio.start(settings_of(plan_)) ? std::nullopt : std::optional(RadioState::Refused);
    return !problem_;
}

void MeshSession::lost_history_was_told()
{
    use_.has_lost_history = false;
    keep_radio_use(parts_.kept, use_);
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
    if (is_name_due()) {
        if (const auto id = say_name(EVERYBODY, false)) waiting_name_ = id;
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

std::optional<uint32_t> MeshSession::send(NodeNumber to, const DataMessage &data, uint8_t hops)
{
    OutgoingPacket packet;
    packet.id = ids_.next(parts_.random());
    PacketHeader header = {};
    header.to = to;
    header.from = number_;
    header.id = packet.id;
    header.hop_limit = header.hop_start = hops;
    header.relayed_by = relay_byte(number_);
    packet.length = seal(channel_, header, data, packet.bytes.data());
    if (!packet.length || !transmitter_.add(packet)) return std::nullopt;
    return packet.id;
}

SendResult MeshSession::send_text(std::string_view text)
{
    if (problem_) return SendResult::RadioIsOff;
    if (text.find_first_not_of(' ') == std::string_view::npos) return SendResult::Empty;
    if (text.size() > LONGEST_TEXT) return SendResult::TooLong;
    const std::optional<uint32_t> id = send(EVERYBODY, { static_cast<uint32_t>(Port::Text), text, false, 0 });
    if (!id) return SendResult::TooManyWaiting;
    history_.messages.add(Conversation::message(number_, *id, parts_.time_of_day().value_or(0), Delivery::Waiting, text));
    history_.message_changed();
    messages_version_++;
    return SendResult::Queued;
}

void MeshSession::done(const std::optional<Finished> &finished)
{
    if (!finished) return;
    if (finished->id == waiting_name_) name_is_done(finished->was_sent);
    keep_radio_use(parts_.kept, use_);
    delivered(finished->id, finished->was_sent ? Delivery::Sent : Delivery::NotSent);
}

void MeshSession::delivered(uint32_t id, Delivery delivery)
{
    if (!history_.messages.delivered(number_, id, delivery)) return;
    history_.message_changed();
    messages_version_++;
}

/* ---- the name of this watch ---- */

bool MeshSession::rename(const char *long_name, const char *short_name)
{
    const NodeNames wanted = names_from(long_name, short_name, number_);
    if (wanted == settings_.names) return true;
    settings_.names = wanted;
    put_name_off(NAME_PUT_OFF_MS);
    waiting_name_.reset();                  /* that is the old one */
    use_.has_said_name = false;             /* also kept: the app may be closed before it is said */
    keep_radio_use(parts_.kept, use_);
    messages_version_++;
    return save_settings();
}

bool MeshSession::set_presence(Presence presence)
{
    settings_.presence = presence;
    if (presence == Presence::Silent) {
        is_name_owed_ = false;
        done(transmitter_.drop(unasked_.id));
    }
    return save_settings();
}

bool MeshSession::set_listening(Listening listening)
{
    settings_.listening = listening;
    return save_settings();
}

NodeNames MeshSession::names_of(NodeNumber number) const
{
    if (number == number_) return names();
    const Node *const node = history_.nodes.find(number);
    return node ? node->names : names_by_number(number);
}

void MeshSession::put_name_off(uint32_t ms)
{
    name_put_off_at_ms_ = parts_.now();
    name_put_off_ms_ = ms;
}

bool MeshSession::is_name_due() const
{
    if (name_put_off_at_ms_ && parts_.now() - *name_put_off_at_ms_ < name_put_off_ms_) return false;
    return !use_.has_said_name || is_name_owed_ || parts_.now() - use_.said_name_at_ms >= NAME_SAID_EVERY_MS;
}

bool MeshSession::may_say_name() const
{
    return !use_.has_said_name || parts_.now() - use_.said_name_at_ms >= NAME_NOT_AGAIN_MS;
}

/* Strangers decide how often somebody without a name writes, so only the time decides how often the watch asks. */
void MeshSession::ask_for_names(Node &of)
{
    const uint32_t now = parts_.now();
    if (asked_at_ms_ && now - *asked_at_ms_ < ASKS_EVERY_MS) return;
    if (of.asked_at_ms && now - *of.asked_at_ms < SAME_NODE_AGAIN_MS) return;
    if (say_name(of.number, true)) asked_at_ms_ = of.asked_at_ms = now;
}

/* The number of the packet, nothing when it is not sent. */
std::optional<uint32_t> MeshSession::send_name(NodeNumber to, bool asks_for_theirs)
{
    uint8_t info[LONGEST_NODE_INFO];
    const size_t size = write_own_node_info(number_, names(), info, sizeof(info));
    return send(to, { static_cast<uint32_t>(Port::NodeInfo), view_of(info, size), asks_for_theirs, 0 });
}

std::optional<uint32_t> MeshSession::say_name(NodeNumber to, bool asks_for_theirs)
{
    if (!may_speak_unasked()) return std::nullopt;
    const std::optional<uint32_t> id = send_name(to, asks_for_theirs);
    if (id) unasked_ = { *id, to };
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
    waiting_name_ = id;
    return SendResult::Queued;
}

/* All that the watch says by itself asks here first. `parts`: as in Transmitter::has_time_to_spare(). */
bool MeshSession::may_speak_unasked(uint32_t parts) const
{
    return presence() == Presence::Announced && transmitter_.has_time_to_spare(parts);
}

/* A radio that never says that it is done may have sent it all the same, so each time it waits twice as long. */
void MeshSession::name_is_done(bool was_sent)
{
    waiting_name_.reset();
    if (!was_sent) return put_name_off(std::clamp(name_put_off_ms_ * 2, NAME_PUT_OFF_MS, NAME_NOT_AGAIN_MS));
    name_put_off_at_ms_.reset();
    name_put_off_ms_ = 0;
    is_name_owed_ = false;
    use_.has_said_name = true;
    use_.said_name_at_ms = parts_.now();
}

/* ---- who is ignored ---- */

Kept MeshSession::keep_who_is_ignored()
{
    history_.node_changed();
    nodes_version_++;
    messages_version_++;
    return history_.save_now() ? Kept::Yes : Kept::NotSaved;
}

/* What the watch wanted to answer it and has not begun yet is dropped too. */
Kept MeshSession::ignore(NodeNumber number)
{
    if (!nodes().find(number)) return Kept::Unknown;
    if (!history_.nodes.ignore(number)) return Kept::TooMany;
    if (unasked_.to == number) done(transmitter_.drop(unasked_.id));
    return keep_who_is_ignored();
}

Kept MeshSession::listen_to(NodeNumber number)
{
    history_.nodes.listen_to(number);
    return keep_who_is_ignored();
}

size_t MeshSession::shown_messages(ShownMessages &shown) const
{
    size_t count = 0;
    for (size_t i = 0; i < messages().count(); i++) {
        const Message &message = messages().newest(i);
        if (!nodes().is_ignored(message.from)) shown[count++] = &message;
    }
    return count;
}

/* ---- what others say ---- */

void MeshSession::heard(LoraPacket &packet)
{
    const std::optional<PacketHeader> header = read_header(packet.bytes.data(), packet.length);
    if (!header) return;
    if (header->from == number_) return delivered(header->id, Delivery::PassedOn);
    if (history_.nodes.is_ignored(header->from)) return;
    const std::optional<ChannelPacket> opened = open_packet(channel_, packet.bytes.data(), packet.length);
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
 * that. Strangers can ask for any number of confirmations, so they stop earlier than the names, which would have no time left
 * otherwise. */
void MeshSession::confirm(const ChannelPacket &packet, uint8_t hops)
{
    if (!may_speak_unasked(PARTS_BEFORE_CONFIRMING)) return;
    const auto id = send(packet.header.from, confirmation_of(packet.header.id), hops);
    if (id) unasked_ = { *id, packet.header.from };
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
    history_.messages.add(Conversation::message(header.from, header.id, parts_.time_of_day().value_or(0),
                                                header.to == EVERYBODY ? Delivery::Heard : Delivery::HeardAlone,
                                                packet.data.payload));
    history_.message_changed();
    messages_version_++;
    if (parts_.new_texts) parts_.new_texts->heard(messages().newest(0), names_of(header.from));
    Node &node = history_.nodes.heard(header.from);
    if (!node.has_said_names) ask_for_names(node);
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
    if (packet.data.wants_response && is_for_us(packet.header) && may_say_name()) {
        is_name_owed_ = presence() == Presence::Announced;
    }
}

}   // namespace mesh
