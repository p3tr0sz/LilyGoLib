/**
 * @file  mesh_session.h
 * @brief One opening of the app: this watch is a node of the mesh from open() on. It keeps what others say, sends what a person
 *        types, and tells the others its name.
 *
 * UI thread only. All of the radio is asked in tick(); nothing waits.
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
#include "transmitter.h"

namespace mesh {

typedef TimeOfDay (*TimeOfDaySource)();     /* in seconds since 1970, as the watch shows it */

/* What the app gets from outside. All of it outlives the session. */
struct MeshParts {
    LoraRadio &radio;
    const TextFile &names_file, &history_file;
    KeptValues &kept;
    Clock now;
    TimeOfDaySource time_of_day;
    Random random;
    MacAddress mac;
    const AppMemory &memory;        /* with NODES and MESSAGES */
};

enum class SendResult : uint8_t { Queued, Empty, TooLong, TooManyWaiting, RadioIsOff };

class MeshSession {
public:
    static constexpr uint32_t TICK_MS = 50;
    static constexpr uint32_t NAME_SAID_EVERY_MS = 3 * 60 * 60 * 1000;
    static constexpr uint32_t NAME_NOT_AGAIN_MS = 10 * 60 * 1000;      /* also when the app is opened again, or somebody asks */

    static constexpr uint32_t ASKS_EVERY_MS = 2 * 60 * 1000;           /* for a name, whoever it is that has none */
    static constexpr uint32_t NEW_NAME_AFTER_MS = 5 * 1000;            /* the person may change the other one too */

    explicit MeshSession(const MeshParts &parts);

    /* The radio is off and what is new is saved. What still waits is not sent. */
    ~MeshSession();
    MeshSession(const MeshSession &) = delete;
    MeshSession &operator=(const MeshSession &) = delete;

    void open();
    void tick();

    SendResult send_text(std::string_view text);

    const NodeNames &names() const { return names_; }
    /* The others hear it a moment later. false: they hold until the app closes, but could not be saved. */
    bool rename(const char *long_name, const char *short_name);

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
    void load_names();
    void heard(LoraPacket &packet);
    void remember_node(const ChannelPacket &packet, const LoraPacket &signal);
    void read(const ChannelPacket &packet);
    void read_text(const ChannelPacket &packet);
    void read_names(const ChannelPacket &packet);
    void done(const std::optional<Finished> &finished);
    void delivered(uint32_t id, Delivery delivery);
    void radio_is_broken();
    bool is_name_due() const;
    bool may_say_name() const;
    void ask_for_names(NodeNumber of);
    void say_name(NodeNumber to, bool asks_for_theirs);
    std::optional<uint32_t> send(NodeNumber to, const DataMessage &data);
    bool is_for_us(const PacketHeader &header) const { return header.to == EVERYBODY || header.to == number_; }

    MeshParts parts_;
    const RadioPlan plan_ = long_fast_in_europe();
    const Channel channel_ = public_channel();
    const NodeNumber number_;
    NodeNames names_;
    History history_;
    RadioUse use_;
    Transmitter transmitter_;
    SeenPackets seen_;
    PacketIds ids_;
    LoraPacket heard_ = {};
    std::optional<RadioState> problem_ = RadioState::Refused;       /* until it is open */
    std::optional<uint32_t> renamed_at_ms_, asked_at_ms_;
    uint32_t nodes_version_ = 0, messages_version_ = 0;
};

}   // namespace mesh
