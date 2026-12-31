/**
 * @file  mesh_session.h
 * @brief This watch as a node of the mesh, from open() on until it is destroyed: once for each opening of the app, and once for each
 *        time without it (background_mesh.h). It keeps what others say, sends what a person types, and tells the others its name.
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
#include "new_texts.h"
#include "radio_use.h"
#include "settings_text.h"
#include "transmitter.h"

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

enum class SendResult : uint8_t { Queued, Empty, TooLong, TooSoon, TooManyWaiting, RadioIsOff };

class MeshSession {
public:
    static constexpr uint32_t TICK_MS = 50;
    static constexpr uint8_t USUAL_HOPS = 3;                           /* as every node does unless it is told otherwise */
    static constexpr uint32_t NAME_SAID_EVERY_MS = 3 * 60 * 60 * 1000;
    static constexpr uint32_t NAME_NOT_AGAIN_MS = 10 * 60 * 1000;      /* also when the app is opened again, or somebody asks */

    static constexpr uint32_t ANNOUNCED_EVERY_MS = 60 * 1000;          /* by a person: every node nearby may answer */
    static constexpr uint32_t ASKS_EVERY_MS = 2 * 60 * 1000;           /* for a name, whoever it is that has none */
    static constexpr uint32_t SAME_NODE_AGAIN_MS = 30 * 60 * 1000;     /* current firmware answers the same node once in 12 hours */
    static constexpr uint32_t NAME_PUT_OFF_MS = 5 * 1000;              /* a new one: the person may change the other one too. A lost one:
                                                                        * at first, then longer and longer */

    explicit MeshSession(const MeshParts &parts);

    /* The radio is off and what is new is saved. What still waits is not sent. */
    ~MeshSession();
    MeshSession(const MeshSession &) = delete;
    MeshSession &operator=(const MeshSession &) = delete;

    void open();        /* once */

    /* false: there are nodes and messages of before that cannot be read at the moment. Who is ignored is not known then. */
    bool knows_history() const { return history_.is_known(); }

    /* There was one that could not be read: who was ignored is not known any more either. True for each session until a person was told. */
    bool has_lost_history() const { return use_.has_lost_history || !knows_history(); }
    void lost_history_was_told();

    void tick();
    void tick_radio();      /* the same without the files, which cannot be written while the watch sleeps */
    bool save() { return history_.save_now(); }

    bool has_problem() const { return problem_.has_value(); }       /* the radio is off, and stays off until start_radio() */
    bool start_radio();                                             /* open() does it too. false: it refuses */
    /* Until something is heard, or the time comes to say the name again, tick() has nothing to do. */
    bool is_at_rest() const { return transmitter_.is_idle(); }

    SendResult send_text(ChannelNumber channel, std::string_view text);

    /* Tells everybody that this watch is here, and asks who they are. Because a person wants it, also when the watch is silent. */
    SendResult announce();

    const NodeNames &names() const { return settings_.names; }
    /* The others hear it a moment later. false: they hold until the session ends, but could not be saved. */
    bool rename(const char *long_name, const char *short_name);

    /* Silent: at once, also what the watch wanted to say by itself and has not begun yet. false: as with rename(). */
    bool set_presence(Presence presence);
    Presence presence() const { return settings_.presence; }

    /* Who listens while the app is closed looks it up when the app has closed. false: as with rename(). */
    bool set_listening(Listening listening);
    Listening listening() const { return settings_.listening; }

    /* Nothing of that node is shown or answered. What it has said before comes back with listen_to(). */
    Kept ignore(NodeNumber number);
    Kept listen_to(NodeNumber number);

    /* As in channel_messages.h. */
    size_t shown_messages(ChannelNumber channel, ShownMessages &shown) const { return mesh::shown_messages(channel, history_, shown); }
    size_t new_messages(ChannelNumber channel) const { return mesh::new_messages(channel, history_); }
    void mark_read(ChannelNumber channel);      /* a person sees its page */

    NodeNumber number() const { return number_; }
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

private:
    void load_settings();
    bool save_settings();
    Kept keep_who_is_ignored();
    void heard(LoraPacket &packet);
    void remember_node(const ChannelPacket &packet, const LoraPacket &signal);
    bool may_speak_unasked(uint32_t parts = 2) const;
    void confirm(const ChannelPacket &packet, uint8_t hops);
    void read(const ChannelPacket &packet);
    void read_text(const ChannelPacket &packet);
    void read_names(const ChannelPacket &packet);
    void done(const std::optional<Finished> &finished);
    void delivered(uint32_t id, Delivery delivery);
    void radio_is_broken();
    void put_name_off(uint32_t ms);
    bool is_name_due() const;
    bool may_say_name() const;
    void ask_for_names(Node &of);
    void name_is_done(bool was_sent);
    std::optional<uint32_t> send_name(NodeNumber to, bool asks_for_theirs);
    std::optional<uint32_t> say_name(NodeNumber to, bool asks_for_theirs);
    std::optional<uint32_t> send(NodeNumber to, const DataMessage &data, uint8_t hops = USUAL_HOPS, ChannelNumber channel = PUBLIC_CHANNEL);
    bool is_for_us(const PacketHeader &header) const { return header.to == EVERYBODY || header.to == number_; }

    MeshParts parts_;
    const RadioPlan plan_ = long_fast_in_europe();
    const Channels channels_ = { public_channel() };
    const NodeNumber number_;
    Settings settings_;
    bool can_save_settings_ = false;                                /* false: they could not be read for lack of memory */
    struct {
        uint32_t id;
        NodeNumber to;
    } unasked_ = {};                                                /* the last packet no person asked for */
    History history_;
    RadioUse use_;
    Transmitter transmitter_;
    SeenPackets seen_;
    PacketIds ids_;
    LoraPacket heard_ = {};
    std::optional<RadioState> problem_ = RadioState::Refused;       /* until it is open */
    std::optional<uint32_t> name_put_off_at_ms_, asked_at_ms_, announced_at_ms_;
    std::optional<uint32_t> waiting_name_;                          /* its packet, until it was sent or lost */
    uint32_t name_put_off_ms_ = 0;
    bool is_name_owed_ = false;                                     /* somebody asked for it */
    uint32_t nodes_version_ = 0, messages_version_ = 0;
};

}   // namespace mesh
