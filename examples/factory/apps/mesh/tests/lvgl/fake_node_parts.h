/**
 * @file  fake_node_parts.h
 * @brief A node with a radio that hears what the test says and files that stay in memory. services/mesh/tests/ has the ones that can do more.
 */
#pragma once

#include "apps/mesh/application/screen_parts.h"
#include "core/app/tests/fake_app_memory.h"
#include "ui_kit/cards.h"
#include "ui_kit/owned.h"

#include <deque>
#include <string>
#include <vector>

namespace mesh {

class HearingRadio final : public LoraRadio {
public:
    bool start(const LoraSettings &) override { return is_on = can_start; }
    void stop() override { is_on = false; }
    LoraEvent poll(LoraPacket &heard) override
    {
        if (events_.empty()) return LoraEvent::Nothing;
        const LoraEvent event = events_.front();
        events_.pop_front();
        if (event == LoraEvent::Heard) {
            heard = air_.front();
            air_.pop_front();
        }
        return event;
    }
    bool is_receiving() override { return false; }
    bool look_at_channel() override
    {
        events_.push_back(LoraEvent::ChannelFree);
        return true;
    }
    bool send(const uint8_t *bytes, size_t length) override
    {
        sent.emplace_back(bytes, bytes + length);
        events_.push_back(LoraEvent::Sent);
        return true;
    }

    void hear_text(NodeNumber from, uint32_t id, const std::string &text) { hear(from, id, static_cast<uint32_t>(Port::Text), text); }

    void hear(NodeNumber from, uint32_t id, uint32_t port, const std::string &payload)
    {
        PacketHeader header = {};
        header.to = EVERYBODY;
        header.from = from;
        header.id = id;
        header.hop_limit = 2;
        header.hop_start = 3;
        LoraPacket packet = {};
        packet.length = seal(public_channel(), header, { port, payload, false, 0 }, packet.bytes.data());
        packet.rssi_dbm = -90;
        packet.snr_db = 6;
        air_.push_back(packet);
        events_.push_back(LoraEvent::Heard);
    }

    std::vector<std::vector<uint8_t>> sent;
    bool can_start = true, is_on = false;

private:
    std::deque<LoraEvent> events_;
    std::deque<LoraPacket> air_;
};

class KeptFile final : public TextFile {
public:
    bool read(std::string &to) const override
    {
        if (!is_damaged) to = text;
        return !is_damaged && !text.empty();
    }
    bool exists() const override { return is_damaged || !text.empty(); }
    bool set_aside() const override { return !(is_damaged = false); }
    bool write(const std::string &from) const override
    {
        if (can_write) text = from;
        return can_write;
    }

    mutable std::string text;
    mutable bool is_damaged = false;
    bool can_write = true;
};

class CountedNotice final : public Notice {
public:
    void heard(const Message &message, const NodeNames &) override { texts.push_back(message.text); }
    void seen() override { texts.clear(); }

    std::vector<std::string> texts;         /* since the person looked */
};

/* What outlives the app: the test may open it again. */
struct FakeNodeParts {
    static constexpr auto BUFFERS = declared_buffers(NODES, MESSAGES);

    /* As the shell before it makes the app, and after that is gone. The node goes on by itself. */
    void open()
    {
        session = std::make_unique<MeshSession>(MeshParts{
            radio, settings_file, history_file, kept, lv_tick_get, [] { return std::optional<int64_t>(1767139200); },
            [] { return uint32_t(4711); }, { 0x8c, 0xbf, 0xea, 0x01, 0x02, 0x03 }, memory, &new_texts });
        session->open();
        timer = ui_start_timer([](lv_timer_t *timer) { static_cast<MeshSession *>(lv_timer_get_user_data(timer))->tick(); },
                               MeshSession::TICK_MS, session.get());
    }
    void close()
    {
        timer.reset();
        session.reset();
    }

    ScreenParts parts() { return { *session, new_texts, notice }; }

    FakeAppMemory memory{ BUFFERS };
    HearingRadio radio;
    KeptFile settings_file, history_file;
    KeptValues kept;
    CountedNotice notice;
    NewTextsToAll new_texts;
    std::unique_ptr<MeshSession> session;
    OwnedTimer timer;
};

}   // namespace mesh
