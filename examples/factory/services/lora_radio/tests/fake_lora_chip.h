/**
 * @file  fake_lora_chip.h
 * @brief A radio chip that notices what a test says, and writes down what it was told to do.
 */
#pragma once

#include "services/lora_radio/polled_lora_radio.h"

#include <algorithm>
#include <string>

inline uint32_t s_lora_test_ms = 0;
inline uint32_t lora_test_clock() { return s_lora_test_ms; }

class FakeLoraChip final : public LoraChip {
public:
    bool set(const LoraSettings &wanted) override
    {
        settings = wanted;
        return says("set", can_set);
    }
    void put_back() override { says("back", true); }
    bool listen() override { return says("listen", can_listen); }
    bool look_at_channel() override { return says("look", can_look); }
    bool send(const uint8_t *, size_t length) override { return says("send" + std::to_string(length), can_send); }
    std::optional<LoraSigns> signs() override { return answers ? std::optional(now) : std::nullopt; }
    bool read(LoraPacket &packet) override
    {
        packet = {};
        packet.bytes[0] = 'x';
        packet.length = 1;
        return says("read", !is_damaged);
    }

    std::string log;            /* "set listen " */
    LoraSettings settings = {};
    LoraSigns now = {};
    bool can_set = true, can_listen = true, can_look = true, can_send = true, is_damaged = false, answers = true;

private:
    bool says(const std::string &what, bool result)
    {
        log += what + " ";
        now = {};
        return result;
    }
};
