/**
 * @file  polled_lora_radio.h
 * @brief The one LoraRadio: it knows what the chip is doing, and does not wait forever for one that does not answer.
 */
#pragma once

#include "core/time/clock.h"
#include "lora_chip.h"

class PolledLoraRadio final : public LoraRadio {
public:
    /* The longest packet with the slowest settings takes about nine seconds. */
    static constexpr uint32_t LONGEST_SENDING_MS = 12000, LONGEST_LOOK_MS = 1000, LONGEST_PACKET_MS = 12000;

    PolledLoraRadio(LoraChip &chip, Clock now) : chip_(chip), now_(now) {}

    bool start(const LoraSettings &settings) override;
    void stop() override;
    LoraEvent poll(LoraPacket &heard) override;
    bool is_receiving() override;
    bool look_at_channel() override;
    bool send(const uint8_t *bytes, size_t length) override;

private:
    enum class Doing : uint8_t { Nothing, Listening, LookingAtChannel, Sending, Broken };

    bool is_on() const { return doing_ != Doing::Nothing && doing_ != Doing::Broken; }
    bool begin(Doing what, bool has_begun);
    bool has_taken_longer_than(uint32_t ms) const { return now_() - since_ms_ > ms; }
    void listen_again();
    LoraEvent listen_after(LoraEvent event);
    LoraEvent say_broken();
    LoraEvent poll_listening(LoraPacket &heard);

    LoraChip &chip_;
    Clock now_;
    Doing doing_ = Doing::Nothing;
    uint32_t since_ms_ = 0;
    bool packet_has_begun_ = false;
};
