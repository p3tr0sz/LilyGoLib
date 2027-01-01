/**
 * @file  fake_mesh.h
 * @brief A radio that does what the test says, files that stay in memory, a clock the test moves, and an open session with all of it.
 */
#pragma once

#include "core/app/tests/fake_app_memory.h"
#include "services/mesh/mesh_session.h"

#include <deque>
#include <memory>
#include <new>
#include <vector>

namespace mesh {

inline uint32_t s_mesh_test_ms = 0;
inline uint32_t mesh_test_clock() { return s_mesh_test_ms; }

/* Any wait may come out of it, and the same ones in every run. */
inline uint32_t s_mesh_test_random = 1;
inline uint32_t mesh_test_random()
{
    s_mesh_test_random = s_mesh_test_random * 1664525u + 1013904223u;
    return s_mesh_test_random >> 16;            /* the lowest bits repeat themselves */
}

class FakeRadio final : public LoraRadio {
public:
    bool start(const LoraSettings &wanted) override
    {
        settings = wanted;
        starts++;
        return is_on = can_start;
    }
    void stop() override { is_on = false; }
    LoraEvent poll(LoraPacket &heard) override
    {
        if (events.empty()) return LoraEvent::Nothing;
        const LoraEvent event = events.front();
        events.pop_front();
        if (event == LoraEvent::Heard) {
            heard = air.front();
            air.pop_front();
        }
        return event;
    }
    bool is_receiving() override { return is_busy; }
    bool look_at_channel() override
    {
        looks++;
        if (can_look && answers) events.push_back(LoraEvent::ChannelFree);
        return can_look;
    }
    bool send(const uint8_t *bytes, size_t length) override
    {
        if (!can_send) return false;
        sent.emplace_back(bytes, bytes + length);
        if (answers) events.push_back(after_sending);
        return true;
    }

    void hear(const std::vector<uint8_t> &bytes)
    {
        LoraPacket packet = {};
        std::copy(bytes.begin(), bytes.end(), packet.bytes.begin());
        packet.length = bytes.size();
        packet.rssi_dbm = -90;
        packet.snr_db = 6;
        air.push_back(packet);
        events.push_back(LoraEvent::Heard);
    }

    LoraSettings settings = {};
    std::deque<LoraEvent> events;
    std::deque<LoraPacket> air;
    std::vector<std::vector<uint8_t>> sent;
    int looks = 0, starts = 0;
    LoraEvent after_sending = LoraEvent::Sent;
    bool is_on = false, can_start = true, can_look = true, can_send = true, is_busy = false;
    bool answers = true;            /* the channel is free, and what is sent goes out */
};

class FakeFile final : public TextFile {
public:
    bool read(std::string &to) const override
    {
        if (has_no_memory) throw std::bad_alloc();
        if (is_damaged) return false;
        to = text;
        return !text.empty();
    }
    bool exists() const override { return is_damaged || !text.empty(); }
    bool set_aside() const override
    {
        if (can_be_set_aside) is_damaged = false;
        return !is_damaged;
    }
    bool write(const std::string &from) const override
    {
        if (has_no_memory) throw std::bad_alloc();
        writes++;
        if (can_write) text = from;
        return can_write;
    }

    mutable std::string text;
    mutable int writes = 0;
    mutable bool is_damaged = false;
    bool can_write = true, has_no_memory = false, can_be_set_aside = true;
};

inline constexpr MacAddress TEST_MAC = { 0x8c, 0xbf, 0xea, 0x01, 0x02, 0x03 };

/* What outlives the app: the test may open one session after the other. */
struct FakeMesh {
    static constexpr auto BUFFERS = declared_buffers(NODES, MESSAGES);

    FakeMesh()
    {
        s_mesh_test_ms = 1000;
        s_mesh_test_random = 1;
    }

    MeshParts parts()
    {
        return { radio, settings_file, history_file, kept, mesh_test_clock, [] { return std::optional<int64_t>(1767139200); },
                 mesh_test_random, TEST_MAC, memory, nullptr };
    }

    std::unique_ptr<MeshSession> open()
    {
        auto session = std::make_unique<MeshSession>(parts());
        session->open();
        return session;
    }

    FakeAppMemory memory{ BUFFERS };
    FakeRadio radio;
    FakeFile settings_file, history_file;
    KeptValues kept;
};

inline void run(MeshSession &session, uint32_t ms)
{
    for (uint32_t done = 0; done < ms; done += MeshSession::TICK_MS) {
        s_mesh_test_ms += MeshSession::TICK_MS;
        session.tick();
    }
}

inline std::vector<uint8_t> packet_of(NodeNumber from, uint32_t id, const DataMessage &data, NodeNumber to = EVERYBODY,
                                      uint8_t hops = 1)
{
    PacketHeader header = {};
    header.to = to;
    header.from = from;
    header.id = id;
    header.hop_limit = 3 - hops;
    header.hop_start = 3;
    std::vector<uint8_t> bytes(LONGEST_PACKET);
    bytes.resize(seal(public_channel(), header, data, bytes.data()));
    return bytes;
}

/* As when its sender wants to know that it arrived. That bit is not hidden. */
inline std::vector<uint8_t> wanting_confirmation(std::vector<uint8_t> bytes)
{
    bytes[12] |= 0x08;
    return bytes;
}

inline std::optional<ChannelPacket> opened(std::vector<uint8_t> &bytes)
{
    return open_packet(public_channel(), bytes.data(), bytes.size());
}

}   // namespace mesh
