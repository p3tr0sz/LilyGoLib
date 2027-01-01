/**
 * @file  transmitter.h
 * @brief Sends one packet after the other: waits a moment, looks whether the channel is free, and stays below the time that one node
 *        may send in an hour.
 */
#pragma once

#include "duty_cycle.h"
#include "packet_header.h"
#include "radio_plan.h"
#include "why_not_sent.h"
#include "core/time/clock.h"
#include "services/lora_radio/lora_radio.h"

#include <array>
#include <optional>

namespace mesh {

typedef uint32_t (*Random)();

struct OutgoingPacket {
    uint32_t id;
    size_t length;
    std::array<uint8_t, LONGEST_PACKET> bytes;
};

struct Finished {
    uint32_t id;
    bool was_sent;
    WhyNotSent why_not;         /* when it was not */
};

class Transmitter {
public:
    static constexpr size_t MOST = 4;
    static constexpr uint32_t LONGEST_WAIT_MS = 10 * 60 * 1000;     /* after that nobody expects the message any more */

    /* All of it outlives the transmitter. */
    Transmitter(LoraRadio &radio, const RadioPlan &plan, DutyCycle &duty_cycle, Clock now, Random random)
        : radio_(radio), plan_(plan), duty_cycle_(duty_cycle), now_(now), random_(random) {}

    /* false: MOST are waiting already. */
    bool add(const OutgoingPacket &packet);

    /* Every few dozen milliseconds. Something: that packet has waited too long and is dropped. */
    std::optional<Finished> tick();

    /* What the radio said, whatever it was. Something: that packet is done. */
    std::optional<Finished> radio_said(LoraEvent event);

    /* For when the radio is off: the packet that waits longest is dropped. Nothing: there is none. */
    std::optional<Finished> give_up_one();

    /* The packet with this number, unless it is on air or others wait before it. Nothing: it was not dropped. */
    std::optional<Finished> drop(uint32_t id);

    /* For what no person has asked for: nothing else waits, and less than one of so many parts of what an hour allows is used. */
    bool has_time_to_spare(uint32_t parts = 2) const;

    bool is_idle() const { return count_ == 0; }
    bool is_on_air() const { return step_ == Step::OnAir; }
    bool has_used_its_time() const { return has_used_its_time_; }      /* it sends again when the hour allows it */

private:
    enum class Step : uint8_t { Waiting, Looking, OnAir };
    struct Queued {
        OutgoingPacket packet;
        uint32_t added_at_ms;
    };

    Queued &first() { return queue_[first_]; }
    void wait_again();
    void begin_next();
    void send_first();
    bool hour_allows_first();
    Finished finish(bool was_sent, WhyNotSent why_not = WhyNotSent::Unknown);

    LoraRadio &radio_;
    const RadioPlan &plan_;
    DutyCycle &duty_cycle_;
    Clock now_;
    Random random_;
    std::array<Queued, MOST> queue_ = {};
    size_t first_ = 0, count_ = 0;
    Step step_ = Step::Waiting;
    uint32_t waits_since_ms_ = 0, wait_ms_ = 0, times_busy_ = 0;
    bool has_used_its_time_ = false;
};

}   // namespace mesh
