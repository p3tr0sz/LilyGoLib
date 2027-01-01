/**
 * @file  mesh_session.h
 * @brief This watch as a node of the mesh, from open() on until it is destroyed. shared_node.h makes it, for everybody who wants it. It
 *        keeps what others say, sends what a person types, and tells the others its name.
 *
 * UI thread only. All of the radio is asked in tick(), which does not wait for the air.
 */
#pragma once

#include "channel.h"
#include "channel_messages.h"
#include "channel_packet.h"
#include "packet_ids.h"
#include "seen_packets.h"
#include "history.h"
#include "lost_history.h"
#include "new_texts.h"
#include "own_name.h"
#include "radio_use.h"
#include "settings_text.h"
#include "transmitter.h"
#include "unasked.h"

#include <array>

namespace mesh {

typedef std::optional<int64_t> TimeOfDay;   /* in seconds since 1970, as the watch shows it. Nothing: it does not know it */
typedef TimeOfDay (*TimeOfDaySource)();

/* Silent: it listens too, and answers nobody. */
enum class RadioState : uint8_t { Refused, Listening, Silent, WaitingToSend, OnAir, HasUsedItsTime, Broken };

/* What a node gets from outside. All of it outlives the session. */
struct MeshParts {
    LoraRadio &radio;
    const TextFile &settings_file, &history_file;
    KeptValues &kept;
    Clock now;
    TimeOfDaySource time_of_day;
    Random random;
    MacAddress mac;
    const AppMemory &memory;        /* with NODES and MESSAGES */
    NewTexts *new_texts;            /* is told of each one that comes. nullptr: nobody is */
};

enum class Kept : uint8_t { Yes, NotSaved, TooMany, Unknown };      /* NotSaved: it holds until the session ends. Unknown: no such node */

enum class SendResult : uint8_t { Queued, Empty, TooLong, TooSoon, TooManyWaiting, RadioIsOff, NumberIsUsed };

class MeshSession {
public:
    static constexpr uint32_t TICK_MS = 50;
    static constexpr uint8_t USUAL_HOPS = 3;                           /* as every node does unless it is told otherwise */
    static constexpr uint32_t ANNOUNCED_EVERY_MS = 60 * 1000;          /* by a person: every node nearby may answer */

    explicit MeshSession(const MeshParts &parts);

    /* The radio is off and what is new is saved. What still waits is not sent. */
    ~MeshSession();
    MeshSession(const MeshSession &) = delete;
    MeshSession &operator=(const MeshSession &) = delete;

    void open();        /* once */

    /* false: there are nodes and messages of before that cannot be read at the moment. Who is ignored is not known then. */
    bool knows_history() const { return history_.is_known(); }

    /* false: there are some that cannot be read at the moment, and nothing a person chooses can be saved. */
    bool knows_settings() const { return can_save_settings_; }

    /* There was one that could not be read: who was ignored is not known any more either. True for each session until a person was told. */
    bool has_lost_history() const { return lost_history_.is_untold() || !knows_history(); }
    void lost_history_was_told() { lost_history_.was_told(); }

    void tick();
    void tick_radio();      /* the same without the files, which cannot be written while the watch sleeps */
    bool save() { return history_.save_now(); }

    bool has_problem() const { return problem_.has_value(); }       /* the radio is off, and stays off until start_radio() */
    bool start_radio();                                             /* open() does it too. false: it refuses */
    /* Until something is heard, or the time comes to say the name again, tick() has nothing to do. */
    bool is_at_rest() const { return transmitter_.is_idle(); }

    SendResult send_text(ChannelNumber channel, std::string_view text);

    /* The same as a packet with a number that somebody else has chosen. One that this watch has used is refused, and 0 too. One that
     * was not queued can be used again. */
    SendResult send_text_as(uint32_t id, ChannelNumber channel, std::string_view text);

    /* A text of this watch that nobody is known to have heard, once more with its number: who has heard it drops it, the others do
     * not. Another text than the one of before is refused. */
    SendResult send_again(uint32_t id, std::string_view text);

    /* Tells everybody that this watch is here, and asks who they are. Because a person wants it, also when the watch is silent. */
    SendResult announce();

    const NodeNames &names() const { return settings_.names; }
    /* The others hear it a moment later. false: they hold until the session ends, but could not be saved. */
    bool rename(const char *long_name, const char *short_name);

    /* Silent: at once, also what the watch wanted to say by itself and has not begun yet. false: as with rename(). */
    bool set_presence(Presence presence);
    Presence presence() const { return settings_.presence; }

    /* Whether the node goes on without the app. false: as with rename(). */
    bool set_listening(Listening listening);
    Listening listening() const { return settings_.listening; }
    /* Nothing: the settings cannot be read, and nobody has said it since. */
    std::optional<Listening> known_listening() const;

    /* Nothing of that node is shown or answered. What it has said before comes back with listen_to(). */
    Kept ignore(NodeNumber number);
    Kept listen_to(NodeNumber number);
    /* The same, but saved with what comes within a minute: for who may change it many times in a row. */
    Kept ignore_and_save_later(NodeNumber number);
    Kept listen_to_and_save_later(NodeNumber number);

    /* As in channel_messages.h. */
    size_t shown_messages(ChannelNumber channel, ShownMessages &shown) const { return mesh::shown_messages(channel, history_, shown); }
    size_t new_messages(ChannelNumber channel) const { return mesh::new_messages(channel, history_); }
    void mark_read(ChannelNumber channel);      /* a person sees its page */

    NodeNumber number() const { return number_; }
    const MacAddress &mac() const { return parts_.mac; }          /* stays the same should the number change */
    /* Of any node, this watch too. */
    NodeNames names_of(NodeNumber number) const;
    TimeOfDay time_of_day() const { return parts_.time_of_day(); }
    const NodeList &nodes() const { return history_.nodes; }
    const Conversation &messages() const { return history_.messages; }
    RadioState radio_state() const;
    const RadioPlan &plan() const { return plan_; }
    typedef std::array<Channel, 1> Channels;
    const Channels &channels() const { return channels_; }          /* a ChannelNumber is the place in it */

    /* Another number each time there is something new to show. */
    uint32_t nodes_version() const { return nodes_version_; }
    uint32_t messages_version() const { return messages_version_; }
    uint32_t ignored_version() const { return ignored_version_; }  /* each time a person changes who is ignored */

private:
    void load_settings();
    bool save_settings();
    void who_is_ignored_changed();
    Kept saved_now(Kept kept);
    void heard(LoraPacket &packet);
    void remember_node(const ChannelPacket &packet, const LoraPacket &signal);
    void confirm(const ChannelPacket &packet, uint8_t hops);
    void read(const ChannelPacket &packet);
    void read_text(const ChannelPacket &packet);
    void read_names(const ChannelPacket &packet);
    void done(const std::optional<Finished> &finished);
    void delivered(uint32_t id, Delivery delivery, WhyNotSent why_not = WhyNotSent::Unknown);
    void radio_is_broken();
    std::optional<uint32_t> send_name(NodeNumber to, bool asks_for_theirs);
    std::optional<uint32_t> say_name(NodeNumber to, bool asks_for_theirs);
    std::optional<uint32_t> send(NodeNumber to, const DataMessage &data, uint8_t hops = USUAL_HOPS);
    bool send_as(uint32_t id, NodeNumber to, const DataMessage &data, uint8_t hops, ChannelNumber channel);
    bool is_used(uint32_t id) const { return ids_.is_used(id) || history_.messages.find(number_, id); }
    SendResult why_not_to_send(std::string_view text) const;
    SendResult queue_text(uint32_t id, ChannelNumber channel, std::string_view text);
    bool is_for_us(const PacketHeader &header) const { return header.to == EVERYBODY || header.to == number_; }

    MeshParts parts_;
    const RadioPlan plan_ = long_fast_in_europe();
    const Channels channels_ = { public_channel() };
    const NodeNumber number_;
    Settings settings_;
    bool knows_listening_ = false;
    bool can_save_settings_ = false;                                /* false: they could not be read for lack of memory */
    History history_;
    RadioUse use_;
    LostHistory lost_history_;
    Transmitter transmitter_;
    OwnName name_{ use_, parts_.now };
    Unasked unasked_{ settings_, transmitter_, parts_.now };
    SeenPackets seen_;
    PacketIds ids_;
    LoraPacket heard_ = {};
    std::optional<RadioState> problem_ = RadioState::Refused;       /* until it is open */
    std::optional<uint32_t> announced_at_ms_;
    uint32_t nodes_version_ = 0, messages_version_ = 0, ignored_version_ = 0;
};

}   // namespace mesh
