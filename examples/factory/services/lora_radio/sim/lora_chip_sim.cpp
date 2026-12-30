/**
 * @file  lora_chip_sim.cpp
 * @brief A radio without air: it hears what send_to_simulated_lora_radio() says, the channel is always free, and what it sends
 *        nobody hears.
 */
#ifndef ARDUINO

#include "../lora_chip.h"
#include "core/time/clock.h"

#include <algorithm>
#include <deque>

namespace {

constexpr uint32_t ON_AIR_MS = 300, LOOK_MS = 30;

class SimulatedChip final : public LoraChip {
public:
    bool set(const LoraSettings &) override { return true; }
    void put_back() override
    {
        doing_ = Doing::Nothing;
        air_.clear();
    }
    bool listen() override { return begin(Doing::Listening); }
    bool look_at_channel() override { return begin(Doing::Looking); }
    bool send(const uint8_t *, size_t) override { return begin(Doing::Sending); }

    std::optional<LoraSigns> signs() override
    {
        const uint32_t passed_ms = milliseconds_since_start() - since_ms_;
        LoraSigns signs = {};
        signs.packet_ended = doing_ == Doing::Listening && !air_.empty();
        signs.channel_seen = doing_ == Doing::Looking && passed_ms >= LOOK_MS;
        signs.sent = doing_ == Doing::Sending && passed_ms >= ON_AIR_MS;
        return signs;
    }

    bool read(LoraPacket &packet) override
    {
        if (air_.empty()) return false;
        packet = air_.front();
        air_.pop_front();
        return true;
    }

    bool hear(const LoraPacket &packet)
    {
        if (doing_ != Doing::Listening) return false;
        air_.push_back(packet);
        return true;
    }

private:
    enum class Doing { Nothing, Listening, Looking, Sending };

    bool begin(Doing what)
    {
        doing_ = what;
        since_ms_ = milliseconds_since_start();
        return true;
    }

    Doing doing_ = Doing::Nothing;
    uint32_t since_ms_ = 0;
    std::deque<LoraPacket> air_;
};

SimulatedChip &simulated_chip()
{
    static SimulatedChip chip;
    return chip;
}

}   // namespace

LoraChip &lora_chip()
{
    return simulated_chip();
}

bool send_to_simulated_lora_radio(const uint8_t *bytes, size_t length, int rssi_dbm, int snr_db)
{
    if (length == 0 || length > LONGEST_LORA_PACKET) return false;
    LoraPacket packet = {};
    std::copy_n(bytes, length, packet.bytes.begin());
    packet.length = length;
    packet.rssi_dbm = static_cast<int16_t>(rssi_dbm);
    packet.snr_db = static_cast<int8_t>(snr_db);
    return simulated_chip().hear(packet);
}

/* The simulator does not sleep. */
void keep_lora_radio_on_in_sleep(const RadioInSleep &) {}

#endif /* !ARDUINO */
