/**
 * @file  mesh_session.h
 * @brief One opening of the app: this watch is a node of the mesh from open() on. It keeps what others say, sends what a person
 *        types, and tells the others its name.
 *
 * UI thread only. All of the radio is asked in tick(), which does not wait for the air.
 */
#pragma once

#include "apps/mesh/domain/channel.h"
#include "apps/mesh/domain/channel_packet.h"
#include "apps/mesh/domain/packet_ids.h"
#include "apps/mesh/domain/seen_packets.h"
#include "apps/mesh/domain/shown_texts.h"
#include "history.h"
#include "mesh_status.h"
#include "radio_use.h"
#include "settings_text.h"
#include "transmitter.h"

#include <array>

namespace mesh {

typedef TimeOfDay (*TimeOfDaySource)();     /* in seconds since 1970, as the watch shows it */

/* What the app gets from outside. All of it outlives the session. */
struct MeshParts {
    LoraRadio &radio;
    const TextFile &settings_file, &history_file;
    KeptValues &kept;
    Clock now;
    TimeOfDaySource time_of_day;
    Random random;
    MacAddress mac;
    const AppMemory &memory;        /* with NODES and MESSAGES */
};

enum class Kept : uint8_t { Yes, NotSaved, TooMany, Unknown };      /* NotSaved: it holds until the app closes. Unknown: no such node */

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

    void open();

    /* There was one that could not be read: who was ignored is not known any more either. */
    bool has_lost_history() const { return has_lost_history_; }

    void tick();

    SendResult send_text(std::string_view text);

    /* Tells everybody that this watch is here, and asks who they are. Because a person wants it, also when the watch is silent. */
    SendResult announce();

    const NodeNames &names() const { return settings_.names; }
    /* The others hear it a moment later. false: they hold until the app closes, but could not be saved. */
    bool rename(const char *long_name, const char *short_name);

    /* Silent: at once, also what the watch wanted to say by itself and has not begun yet. false: as with rename(). */
    bool set_presence(Presence presence);
    Presence presence() const { return settings_.presence; }

    /* Nothing of that node is shown or answered. What it has said before comes back with listen_to(). */
    Kept ignore(NodeNumber number);
    Kept listen_to(NodeNumber number);

    /* The newest first, without those of nodes that are ignored. Returns how many. */
    typedef std::array<const Message *, Conversation::MOST> ShownMessages;
    size_t shown_messages(ShownMessages &shown) const;

    NodeNumber number() const { return number_; }
    /* Of any node, this watch too. */
    NodeNames names_of(NodeNumber number) const;
    TimeOfDay time_of_day() const { return parts_.time_of_day(); }
    const NodeList &nodes() const { return history_.nodes; }
    const Conversation &messages() const { return history_.messages; }
    RadioState radio_state() const;
    void write_status(StatusText &text) const { mesh::write_status(radio_state(), plan_, channel_.name, text); }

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
    std::optional<uint32_t> send(NodeNumber to, const DataMessage &data, uint8_t hops = USUAL_HOPS);
    bool is_for_us(const PacketHeader &header) const { return header.to == EVERYBODY || header.to == number_; }

    MeshParts parts_;
    const RadioPlan plan_ = long_fast_in_europe();
    const Channel channel_ = public_channel();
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
    bool has_lost_history_ = false;
    bool is_name_owed_ = false;                                     /* somebody asked for it */
    uint32_t nodes_version_ = 0, messages_version_ = 0;
};

}   // namespace mesh
